#include "loot.hpp"
#include <algorithm>
#include <limits>
#include <vector>
namespace mmo::items {
namespace {
constexpr uint64_t lifetime=3000;
constexpr size_t max_victims=100000,max_drops=100000;
bool material_ok(Family f){return int(f)>=int(Family::ore)&&int(f)<=int(Family::herb);}
bool input_ok(const DeathInput&d){
    return d.victim_kind==3&&d.key.victim&&d.key.life&&d.event_id&&d.tick<=UINT64_MAX-lifetime&&
           valid_owner(d.killer)&&d.level>=1&&d.level<=100&&int(d.source)<=int(LootSource::raid_boss)&&
           material_ok(d.material)&&d.space==0&&d.x_centi>=0&&d.x_centi<1000000&&d.y_centi>=0&&d.y_centi<1000000;
}
bool same(const DeathInput&a,const DeathInput&b){
    return a.key==b.key&&a.victim_kind==b.victim_kind&&a.event_id==b.event_id&&a.tick==b.tick&&
           a.killer==b.killer&&a.level==b.level&&a.source==b.source&&a.material==b.material&&
           a.x_centi==b.x_centi&&a.y_centi==b.y_centi&&a.space==b.space;
}
uint64_t mix(uint64_t v){
    v+=0x9e3779b97f4a7c15ULL;v=(v^(v>>30))*0xbf58476d1ce4e5b9ULL;
    v=(v^(v>>27))*0x94d049bb133111ebULL;return v^(v>>31);
}
uint32_t randn(uint64_t&s,uint32_t n){s=mix(s);return uint32_t(s%n);}
std::vector<AffixKind> possible(Family f){
    if(f==Family::sword||f==Family::bow||f==Family::staff||f==Family::greatsword)return {AffixKind::damage,AffixKind::crit_bp};
    if(f==Family::shield)return {AffixKind::armor};
    if(f==Family::boots)return {AffixKind::armor,AffixKind::hp,AffixKind::mp,AffixKind::speed_bp};
    if(f==Family::amulet)return {AffixKind::hp,AffixKind::mp,AffixKind::crit_bp,AffixKind::speed_bp};
    return {AffixKind::armor,AffixKind::hp,AffixKind::mp};
}
int affix_value(AffixKind k,int grade){
    switch(k){
        case AffixKind::damage:case AffixKind::armor:return grade;
        case AffixKind::hp:case AffixKind::mp:return grade*3;
        case AffixKind::crit_bp:return grade*10;
        case AffixKind::speed_bp:return grade*5;
        default:return 0;
    }
}
}
int grade_for_level(int level){
    if(level<1||level>100)return 0;
    constexpr int levels[]={1,10,25,40,60,80};
    return int(std::upper_bound(std::begin(levels),std::end(levels),level)-std::begin(levels));
}
DropSpec LootAuthority::roll(const DeathInput&d)const{
    const int grade=grade_for_level(d.level);
    uint64_t rng=mix(seed_^(uint64_t(d.key.victim)<<32)^uint64_t(d.key.life));
    constexpr int gear_bp[]={45,250,1200,3000};
    DropSpec out;
    if(int(randn(rng,10000))<gear_bp[int(d.source)]){
        const bool legacy=d.roll_table==1;
        const int weapon_or_gear=int(randn(rng,legacy?9:10))+1;
        auto family=weapon_or_gear==10?Family::greatsword:Family(weapon_or_gear);
        int variant=(int(family)>=int(Family::head)&&int(family)<=int(Family::boots))?int(randn(rng,legacy?3:4)):0;
        out.definition=def_id(family,grade,variant);out.qty=1;
        const auto q=randn(rng,10000);
        out.quality=q<8000?Quality::common:q<9600?Quality::fine:q<9950?Quality::rare:Quality::master;
        int n=out.quality==Quality::master?2:out.quality==Quality::rare?1:out.quality==Quality::fine?int(randn(rng,2)):0;
        auto kinds=possible(family);
        for(int i=0;i<n&&!kinds.empty();++i){
            size_t k=randn(rng,uint32_t(kinds.size()));auto type=kinds[k];
            out.affixes[size_t(i)]={type,affix_value(type,grade)};kinds.erase(kinds.begin()+k);
        }
    }else if(int(randn(rng,10000))<1800){
        out.definition=def_id(d.material,grade);out.qty=1+int(randn(rng,2));
    }
    return out;
}
const Drop* LootAuthority::drop(DeathKey key)const{
    auto it=drops_.find(key);return it==drops_.end()?nullptr:&it->second;
}
void LootAuthority::expire(uint64_t tick){
    for(auto it=drops_.begin();it!=drops_.end();){
        if(tick>it->second.expires)it=drops_.erase(it);else ++it;
    }
}
RollResult LootAuthority::resolve(const DeathInput&d){
    if(!input_ok(d))return {LootCode::invalid};
    auto it=last_death_.find(d.key.victim);
    if(it!=last_death_.end()){
        if(d.key.life==it->second.key.life)return same(d,it->second)?RollResult{LootCode::ok,true,bool(roll(it->second))}:RollResult{LootCode::stale};
        if(d.key.life<it->second.key.life||d.tick<it->second.tick)return {LootCode::stale};
    }else if(last_death_.size()>=max_victims)return {LootCode::full};
    expire(d.tick);
    auto death=d;death.roll_table=2; // authority, not a caller, chooses current loot table
    auto spec=roll(death);
    if(spec&&drops_.size()>=max_drops)return {LootCode::full};
    if(spec){
        Item test{0,spec.definition,spec.quality,spec.qty,false,spec.affixes,d.killer,Location::bag,-1};
        if(!valid_item(test))return {LootCode::invalid};
        if(!drops_.emplace(d.key,Drop{death,spec,d.tick+lifetime,0}).second)return {LootCode::stale};
    }
    last_death_[d.key.victim]=death;
    return {LootCode::ok,false,bool(spec)};
}
ClaimResult LootAuthority::claim(Ledger&ledger,OwnerId owner,DeathKey key,uint64_t tick,int32_t x,int32_t y,uint32_t space){
    auto it=drops_.find(key);if(it==drops_.end())return {LootCode::not_found};
    auto&v=it->second;
    if(owner!=v.death.killer)return {LootCode::not_owner};
    if(v.claimed)return {LootCode::ok,true,v.claimed};
    if(tick>v.expires)return {LootCode::expired};
    if(tick<v.death.tick||space!=v.death.space)return {LootCode::invalid};
    int64_t dx=int64_t(x)-v.death.x_centi,dy=int64_t(y)-v.death.y_centi;
    if(dx<-150||dx>150||dy<-150||dy>150||dx*dx+dy*dy>22500)return {LootCode::out_of_range};
    auto id=ledger.grant(owner,v.spec.definition,v.spec.quality,v.spec.qty,v.spec.affixes);
    if(!id)return {LootCode::full};
    v.claimed=id;return {LootCode::ok,false,id};
}
}
