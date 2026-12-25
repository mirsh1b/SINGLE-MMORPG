#include "npc_trade.hpp"
#include <algorithm>
#include <limits>
#include <tuple>
namespace mmo::economy {
using namespace items;
namespace {
int score(const Item*i,int job){
    if(!i)return 0;
    auto b=bonuses(*i);
    // Integer common metric: meaningful class preference, no RNG or fake
    // item stats. Offhand loss counted for two-handed weapon candidates.
    constexpr int damage[]={17,22,22,25},armor[]={18,11,10,13},mp[]={1,2,4,2};
    job=std::clamp(job,0,3);
    return b.damage*damage[job]+b.armor*armor[job]+b.hp*2+b.mp*mp[job]+
           (b.crit_bp*2+b.speed_bp*3)/100;
}
int upgrade(const Ledger&items,const Inventory&inv,const Item&i,int job,int level){
    auto*d=definition(i.definition);
    if(!d||d->slot==EquipSlot::none||!class_ok(*d,job,level))return INT32_MIN;
    int slot=int(d->slot);
    auto*old=items.item(inv.equipped[size_t(slot)]);
    auto*main=items.item(inv.equipped[size_t(EquipSlot::main_hand)]);
    auto*off=items.item(inv.equipped[size_t(EquipSlot::off_hand)]);
    if(d->slot==EquipSlot::off_hand&&(!main||definition(main->definition)->two_handed))return INT32_MIN;
    int delta=score(&i,job)-score(old,job);
    if(d->slot==EquipSlot::main_hand&&d->two_handed&&off){
        if(old&&std::none_of(inv.bag.begin(),inv.bag.end(),[](auto id){return id==0;}))return INT32_MIN;
        delta-=score(off,job);
    }
    return delta;
}
int pct(int n,int d){return d>0?std::clamp(int(int64_t(n)*100/d),0,100):100;}
bool material(Family f){return int(f)>=int(Family::ore)&&int(f)<=int(Family::legacy_material);}
bool usable_here(const Definition&d,int job,int level){
    return d.slot!=EquipSlot::none&&class_ok(d,job,level);
}
}
TradePlan choose_trade(const Ledger&items,const Market&market,OwnerId owner,
                       int job,int level,int gold,int hp,int maxHp,int energy,int maxEnergy,
                       int sellThreshold){
    TradePlan out;const auto*inv=items.inventory(owner);
    if(!inv||inv->job!=job||job<0||job>3||level<1||hp<=0||gold<0)return out;
    const bool needy=pct(hp,maxHp)<65||pct(energy,maxEnergy)<50;
    int food=0;int best_delta=0;int all_material=0;
    for(auto id:inv->bag){
        auto*i=items.item(id);if(!i||i->owner!=owner||i->location!=Location::bag)continue;
        auto*d=definition(i->definition);if(!d)continue;
        if(d->family==Family::food&&class_ok(*d,job,level))food+=i->qty;
        if(material(d->family)&&!i->starter)all_material+=i->qty;
        int delta=upgrade(items,*inv,*i,job,level);
        if(delta>best_delta||(delta==best_delta&&delta>0&&i->id<out.equip_item)){
            out.equip_item=i->id;best_delta=delta;
        }
    }
    const bool space=std::any_of(inv->bag.begin(),inv->bag.end(),[](auto id){return id==0;});
    out.consume_food=needy&&food>0;
    out.wants_food=needy&&food==0&&gold>=2&&space;
    // Real loot first; legacy/raw collection may be sold but is deliberately
    // lower priority. Never sell equipped/bound or a useful pending upgrade.
    int sell_score=-1;
    for(auto id:inv->bag){
        const auto*i=items.item(id);
        if(!i||i->owner!=owner||i->location!=Location::bag||i->starter||i->id==out.equip_item)continue;
        auto*d=definition(i->definition);if(!d)continue;
        int score_sell=-1,price=0;
        if(material(d->family)){
            // Family 19 is the legacy generic material, not a combat drop.
            score_sell=(int(d->family)==19?10:50)+i->qty+
                (all_material>=std::clamp(sellThreshold,1,20)?20:0)+(gold<8?15:0);
            price=std::max(1,d->grade);
        }else if(d->slot!=EquipSlot::none){
            bool same_class=d->required_class<0||d->required_class==job;
            int delta=upgrade(items,*inv,*i,job,level);
            if(delta>0)continue;
            // Keep same-class future gear; invalid/duplicate inferior gear
            // can be traded. Never sell a future upgrade merely because level
            // is not met in the current tick.
            if(same_class&&d->required_level>level)continue;
            score_sell=usable_here(*d,job,level)?22:36;
            price=18+d->grade*6+int(i->quality)*8;
        }
        if(score_sell>sell_score||(score_sell==sell_score&&score_sell>=0&&i->id<out.sell_item)){
            sell_score=score_sell;out.sell_item=i->id;out.sell_qty=i->qty;out.unit_price=price;
        }
    }
    // Real existing offers only. Reserve enough purse to eat if depleted.
    // Prefer best stat gain per coin; ties use stable listing ID.
    unsigned active=0;
    for(auto&[id,list]:market.listings()){
        if(list.seller==owner&&items.escrow_item(id))active++;
    }
    if(active>=20){out.sell_item=0;out.sell_qty=0;out.unit_price=0;}
    int64_t best_value=-1;
    if(!space)return out;
    for(auto&[id,list]:market.listings()){
        if(list.seller==owner||list.state!=ListingState::active||list.remaining<1||
           list.unit_price<=0||list.unit_price>gold-(out.wants_food?2:0))continue;
        auto*i=items.escrow_item(id);if(!i||i->owner!=list.seller)continue;
        int delta=upgrade(items,*inv,*i,job,level);
        if(delta<=best_delta)continue;
        int64_t value=int64_t(delta-best_delta)*10000/list.unit_price;
        if(value>best_value||(value==best_value&&id<out.buy_listing)){best_value=value;out.buy_listing=id;}
    }
    return out;
}
}
