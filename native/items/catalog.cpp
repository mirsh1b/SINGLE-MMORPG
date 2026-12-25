#include "catalog.hpp"
#include <algorithm>
namespace mmo::items {
Bonuses& Bonuses::operator+=(const Bonuses& b){
    damage+=b.damage;armor+=b.armor;hp+=b.hp;mp+=b.mp;crit_bp+=b.crit_bp;speed_bp+=b.speed_bp;return *this;
}
namespace {
constexpr int levels[]={1,10,25,40,60,80};
const char* names[]={"","Меч","Лук","Посох","Щит","Шлем","Нагрудник","Поножи","Сапоги","Амулет",
    "Еда","Лечебный тоник","Тоник маны","Руда","Древесина","Кожа","Волокно","Травы","Катализатор","Старое сырьё","Двуручный меч"};
constexpr const char* keys[]={"","sword","bow","staff","shield","head","body","legs","boots","amulet",
    "food","hp_tonic","mp_tonic","ore","wood","hide","fiber","herb","catalyst","legacy_material","greatsword"};
bool armor(Family f){return int(f)>=int(Family::head)&&int(f)<=int(Family::boots);}
bool weapon_family(Family f){return (int(f)>=int(Family::sword)&&int(f)<=int(Family::staff))||f==Family::greatsword;}
int cap(AffixKind k,int grade){
    switch(k){
        case AffixKind::damage:case AffixKind::armor:return grade*2;
        case AffixKind::hp:case AffixKind::mp:return grade*5;
        case AffixKind::crit_bp:return grade*20;
        case AffixKind::speed_bp:return grade*10;
        default:return 0;
    }
}
bool allowed_affix(Family f,AffixKind k){
    switch(k){
        case AffixKind::damage:return weapon_family(f);
        case AffixKind::armor:return armor(f)||f==Family::shield;
        case AffixKind::hp:case AffixKind::mp:return armor(f)||f==Family::amulet;
        case AffixKind::crit_bp:return weapon_family(f)||f==Family::amulet;
        case AffixKind::speed_bp:return f==Family::boots||f==Family::amulet;
        default:return false;
    }
}
}
DefinitionId def_id(Family f,int grade,int variant){
    int family=int(f);
    if(family<1||family>20||grade<1||grade>6||(f==Family::legacy_material&&grade!=1)||variant<0||variant>(armor(f)?3:0))return 0;
    return DefinitionId(family*100+grade*10+variant);
}
const char* family_key(Family f){int i=int(f);return i>=1&&i<=20?keys[i]:"unknown";}
const char* slot_key(EquipSlot s){
    constexpr const char* slots[]={"main_hand","off_hand","head","body","legs","boots","accessory"};
    int i=int(s);return i>=0&&i<7?slots[i]:"";
}
const std::vector<Definition>& catalog(){
    static const std::vector<Definition> all=[](){
        std::vector<Definition> v;
        for(int i=1;i<=20;++i)for(int g=1;g<=(i==19?1:6);++g){
            const auto f=Family(i);
            for(int variant=0;variant<=(armor(f)?3:0);++variant){
                Definition d;d.id=def_id(f,g,variant);d.family=f;d.grade=g;d.required_level=levels[g-1];
                d.name=names[i];d.icon=keys[i];
                if(weapon_family(f)){
                    d.required_class=f==Family::greatsword?3:i-1;d.slot=EquipSlot::main_hand;d.two_handed=f!=Family::sword;
                    d.base.damage=f==Family::greatsword?5+4*(g-1):3+3*(g-1);
                }else if(f==Family::shield){
                    d.required_class=0;d.slot=EquipSlot::off_hand;d.base.armor=3+g*2;
                }else if(armor(f)){
                    const char* variants[]={"Тяжёлый: ","Кожаный: ","Тканевый: ","Боевой: "};
                    d.name=variants[variant]+d.name;d.icon+="_"+std::to_string(variant);
                    d.required_class=variant;
                    d.slot=EquipSlot(int(EquipSlot::head)+(i-int(Family::head)));
                    d.base.armor=(variant==0?3:variant==2?1:2)*g+(f==Family::body?g:0);
                    if(f==Family::body){d.base.hp=2*g;d.base.mp=variant==2?3*g:g;}
                }else if(f==Family::amulet){
                    d.slot=EquipSlot::accessory;d.base.hp=2*g;d.base.mp=2*g;
                }else if(f==Family::food||f==Family::hp_tonic||f==Family::mp_tonic){
                    d.max_stack=20;
                }else{
                    d.max_stack=f==Family::catalyst?10:50;
                }
                v.push_back(std::move(d));
            }
        }
        return v;
    }();
    return all;
}
const Definition* definition(DefinitionId id){
    auto& v=catalog();
    auto it=std::lower_bound(v.begin(),v.end(),id,[](const Definition& d,DefinitionId key){return d.id<key;});
    return it!=v.end()&&it->id==id?&*it:nullptr;
}
bool class_ok(const Definition&d,int job,int level){
    return job>=0&&job<=3&&level>=d.required_level&&(d.required_class<0||d.required_class==job);
}
bool valid_item(const Item&i){
    auto*d=definition(i.definition);
    if(!d||int(i.quality)>3||i.qty<1||i.qty>d->max_stack)return false;
    if(d->slot==EquipSlot::none&&i.quality!=Quality::common)return false;
    if(i.starter&&(d->grade!=1||d->slot==EquipSlot::none||i.quality!=Quality::common))return false;
    int count=0;AffixKind prior=AffixKind::none;bool gap=false;
    for(const auto&a:i.affixes){
        if(a.kind==AffixKind::none){if(a.amount)return false;gap=true;continue;}
        if(gap||prior==a.kind||!allowed_affix(d->family,a.kind)||a.amount<1||a.amount>cap(a.kind,d->grade))return false;
        prior=a.kind;++count;
    }
    const int max_affix[]={0,1,1,2};
    const int min_affix[]={0,0,1,1};
    return count>=min_affix[int(i.quality)]&&count<=max_affix[int(i.quality)];
}
bool stack_compatible(const Item&a,const Item&b){
    auto*d=definition(a.definition);
    if(!d||d->max_stack<=1||a.definition!=b.definition||a.quality!=b.quality||a.starter!=b.starter)return false;
    for(size_t i=0;i<2;++i)if(a.affixes[i].kind!=b.affixes[i].kind||a.affixes[i].amount!=b.affixes[i].amount)return false;
    return true;
}
Bonuses bonuses(const Item&i){
    if(!valid_item(i))return {};
    auto b=definition(i.definition)->base;
    constexpr int scale[]={100,104,110,117};int q=scale[int(i.quality)];
    auto mul=[&](int n){return (n*q+50)/100;};
    b.damage=mul(b.damage);b.armor=mul(b.armor);b.hp=mul(b.hp);b.mp=mul(b.mp);
    for(const auto&a:i.affixes){
        switch(a.kind){
            case AffixKind::damage:b.damage+=a.amount;break;
            case AffixKind::armor:b.armor+=a.amount;break;
            case AffixKind::hp:b.hp+=a.amount;break;
            case AffixKind::mp:b.mp+=a.amount;break;
            case AffixKind::crit_bp:b.crit_bp+=a.amount;break;
            case AffixKind::speed_bp:b.speed_bp+=a.amount;break;
            default:break;
        }
    }
    return b;
}
}
