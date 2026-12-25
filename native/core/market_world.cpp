#include "world.hpp"
#include "../economy/npc_trade.hpp"
#include <algorithm>
namespace mmo {
namespace {
constexpr uint32_t market_station=1004,market_room=4,merchant_id=4;
constexpr int node_capacity=120;
constexpr uint64_t list_ttl=3600;
const MarketWalletResolver empty_resolver{};
bool material(items::Family f){return int(f)>=int(items::Family::ore)&&int(f)<=int(items::Family::legacy_material);}
int retail(const items::Item&v){
    auto*d=items::definition(v.definition);
    // Only the finite entry-tier offers are cheap enough for early
    // real sales to fund them. No replacement gear is minted.
    if(d->grade==1&&v.quality<=items::Quality::fine)return 14+int(v.quality)*4;
    return 18+d->grade*6+int(v.quality)*8;
}
bool actual_loot(const World&w,items::OwnerId owner,items::ItemId id){
    if(!id)return false;
    for(const auto&[key,drop]:w.loot().drops())if(drop.death.killer==owner&&drop.claimed==id)return true;
    return false;
}
items::MarketRequest request_for(const World&w,items::OwnerId owner,items::MarketAction action,items::ListingId listing=0,
                                 items::ItemId item=0,int qty=0,int price=0,uint64_t ttl=0){
    const auto*inv=w.gear().inventory(owner);const auto*offer=w.market().listing(listing);
    return {action,listing,item,qty,price,w.market().next_serial(owner),inv?inv->revision:0,offer?offer->revision:0,ttl};
}
auto decision(const World&w,const Actor&a,int threshold){
    const auto cap=stats(a);
    auto plan=economy::choose_trade(w.gear(),w.market(),w.owner(a),int(a.job),a.level,a.gold,a.hp,cap.hp,a.energy,cap.energy,threshold);
    // A real claimed combat material takes priority over ordinary world
    // gathering; its unique item ID is carried in the trip until sale.
    for(const auto&[key,drop]:w.loot().drops())if(drop.death.killer==w.owner(a)&&drop.claimed){
        auto*v=w.gear().item(drop.claimed);
        if(!v||v->owner!=w.owner(a)||v->location!=items::Location::bag||v->starter)continue;
        auto*d=items::definition(v->definition);
        if(!material(d->family))continue;
        plan.sell_item=v->id;plan.sell_qty=v->qty;plan.unit_price=std::max(1,d->grade);break;
    }
    return plan;
}
}
void World::start_market(){
    resources_.clear();for(const auto&s:terrain_.landmarks())resources_.push_back({s.kind==SiteKind::town||s.kind==SiteKind::inn?0:node_capacity,0});
    // One finite initial shop endowment, never repeated on reload or restock.
    // The existing actor is a real resident, not a decorative clone.
    if(people_.size()>=merchant_id){
        auto&a=people_[merchant_id-1];a.gold=200;
        for(auto family:{items::Family::sword,items::Family::bow,items::Family::staff,items::Family::greatsword})
            gear_.grant(owner(a),items::def_id(family,1),items::Quality::fine,1,{{items::Affix{items::AffixKind::damage,1},items::Affix{}}});
    }
}
int World::material_count(const Actor&a)const{
    int count=0;if(auto*inv=gear_.inventory(owner(a)))for(auto id:inv->bag)if(auto*v=gear_.item(id))
        if(material(items::definition(v->definition)->family))count+=v->qty;
    return count;
}
int World::trade_gear_count(const Actor&a)const{
    int count=0;if(auto*inv=gear_.inventory(owner(a)))for(auto id:inv->bag)if(auto*v=gear_.item(id))
        if(!v->starter&&items::definition(v->definition)->slot!=items::EquipSlot::none)++count;
    return count;
}
bool World::market_goal_active(uint32_t id)const{
    auto it=economy_trips_.find(id);return it!=economy_trips_.end()&&it->second.goal!=EconomyGoal::none;
}
int* World::market_wallet(items::OwnerId id,const MarketWalletResolver& resolve){
    if(!gear_.inventory(id))return nullptr;
    if(id==items::profile(slot_))return &player().gold;
    if(id>=2&&id<=people_.size()&&people_[size_t(id)-1].id==id)return &people_[size_t(id)-1].gold;
    if(id>items::profile_base&&id<=items::profile_base+5&&resolve)return resolve(id);
    return nullptr;
}
items::MarketAccess World::market_access(const Actor&a)const{
    if(a.hp<=0||combat_space(a)!=0||fight_view(combat_ref(a)).in_combat_until>time_||!station_open(market_station))return {market_room,false};
    for(const auto&r:terrain_.interiors())if(r.id==market_room&&r.contains(a.pos.x,a.pos.y)){
        for(const auto&s:staff_stations())if(s.id==market_station){
            bool near=distance(a.pos,s.customer)<=1.6||(a.id==merchant_id&&distance(a.pos,s.staff)<.25);
            return {market_room,near};
        }
    }
    return {market_room,false};
}
items::MarketResult World::market_request(Actor&a,const items::MarketRequest&r,const MarketWalletResolver&inactive){
    if(!a.id||a.id>people_.size()||&people_[a.id-1]!=&a)return {items::MarketCode::forbidden};
    auto own=owner(a);items::WalletView buyer{own,&a.gold},seller;
    if(r.action==items::MarketAction::buy)if(auto*v=market_.listing(r.listing)){
        seller={v->seller,market_wallet(v->seller,inactive)};
    }
    auto result=market_.request(gear_,own,r,market_access(a),time_,buyer,seller);
    if(result&&!result.replay){
        ++a.actions;
        if(r.action==items::MarketAction::buy&&seller.owner>=2&&seller.owner<=people_.size())
            ++people_[size_t(seller.owner)-1].actions;
    }
    return result;
}
bool World::start_economy_trip(Actor&a,EconomyGoal goal,items::ItemId preferred_sale){
    if(a.visiting_room||combat_space(a)!=0||a.hp<=0)return false;
    uint32_t station=goal==EconomyGoal::market?market_station:1001;
    for(const auto&s:staff_stations())if(s.id==station){
        auto path=terrain_.path(a.pos,s.customer);if(path.empty()&&distance(a.pos,s.customer)>.2)return false;
        ledger_.stop_rest(a);a.way=std::move(path);a.cursor=0;a.target=-1;
        economy_trips_[a.id]={goal,0,preferred_sale};a.intent=Intent::travel;return true;
    }
    return false;
}
void World::stop_economy_trip(Actor&a,uint64_t retry){
    economy_trips_[a.id]={EconomyGoal::none,retry};a.way.clear();a.cursor=0;a.velocity={};
    a.target=-1;a.next_plan=time_+3+a.id%8;
}
bool World::market_use_food(Actor&a){
    const auto cap=stats(a);
    if(time_<a.next_action||a.hp<=0||(a.hp*100>=cap.hp*65&&a.energy*100>=cap.energy*50))return false;
    if(auto*inv=gear_.inventory(owner(a)))for(auto id:inv->bag)if(auto*v=gear_.item(id))
        if(items::definition(v->definition)->family==items::Family::food){
            items::Request use{items::Action::use,id,v->slot,-1,1,gear_.next_serial(owner(a)),inv->revision};
            if(item_request(a,use)){++a.actions;a.next_action=time_+20;a.intent=Intent::recover;return true;}
        }
    return false;
}
bool World::market_visit(Actor&a,int sell_at){
    if(a.id<=merchant_id||a.visiting_room||a.hp<=0)return false;
    if(market_use_food(a))return true;
    auto&trip=economy_trips_[a.id];
    const auto&resolver=tick_wallets_?*tick_wallets_:empty_resolver;
    auto own=owner(a);
    if(trip.goal!=EconomyGoal::none){
        uint32_t station=trip.goal==EconomyGoal::market?market_station:1001;
        Vec target{};bool found=false;
        for(const auto&s:staff_stations())if(s.id==station){target=s.customer;found=true;break;}
        if(!found){stop_economy_trip(a,time_+300);return false;}
        if(distance(a.pos,target)>.4){
            // Combat/loot pursuit may have replaced the path. Replan to the
            // actual destination, never treat a foreign path as arrival.
            if(a.cursor>=a.way.size()||a.way.empty()||distance(a.way.back(),target)>.4){
                if(!start_economy_trip(a,trip.goal,trip.preferred_sale)){stop_economy_trip(a,time_+300);return false;}
            }
            follow(a);a.intent=Intent::travel;return true;
        }
        a.velocity={};
        if(time_<trip.retry)return true;
        if(trip.goal==EconomyGoal::tavern){
            if(station_open(1001)&&bag_food(a)==0&&a.gold>=2){
                auto r=service(a,1001,services::Action::buy_food,std::min(2,a.gold/2),ledger_.next_serial(a.id));
                if(r&&!r.replay){++a.actions;a.intent=Intent::recover;market_use_food(a);}
            }
            stop_economy_trip(a,time_+200);return true;
        }
        if(!market_access(a).allowed){stop_economy_trip(a,time_+200);return false;}
        auto plan=decision(*this,a,sell_at);
        if(trip.preferred_sale)if(auto*v=gear_.item(trip.preferred_sale)){
            auto*d=items::definition(v->definition);
            if(v->owner==own&&v->location==items::Location::bag&&material(d->family)){
                plan.sell_item=v->id;plan.sell_qty=v->qty;plan.unit_price=std::max(1,d->grade);
            }
        }
        // Claim cancelled/expired lots only by the actual owner at the market.
        for(auto&[id,listing]:market_.listings())if(listing.seller==own&&
           (listing.state==items::ListingState::expired||listing.state==items::ListingState::cancelled)){
            if(market_request(a,request_for(*this,own,items::MarketAction::claim,id),resolver))break;
        }
        if(plan.buy_listing)if(auto*listing=market_.listing(plan.buy_listing))if(auto*v=gear_.escrow_item(listing->id)){
            auto bought=market_request(a,request_for(*this,own,items::MarketAction::buy,listing->id,v->id,1,listing->unit_price),resolver);
            if(bought){
                auto*item=gear_.item(bought.item);auto*d=item?items::definition(item->definition):nullptr;
                if(d&&d->slot!=items::EquipSlot::none){
                    items::Request equip{items::Action::equip,item->id,item->slot,int(d->slot),1,gear_.next_serial(own),gear_.inventory(own)->revision};
                    if(item_request(a,equip)){++a.actions;a.intent=Intent::sell;}
                }
                trip.retry=time_+10;return true;
            }
        }
        if(plan.sell_item){
            auto listed=market_request(a,request_for(*this,own,items::MarketAction::list,0,plan.sell_item,plan.sell_qty,plan.unit_price,list_ttl),resolver);
            if(listed){a.intent=Intent::sell;trip.preferred_sale=0;trip.retry=time_+30;return true;}
        }
        // After actual transactions, shop for food only if ill/low and can pay.
        const auto cap=stats(a);
        if(bag_food(a)==0&&a.gold>=2&&(a.hp*100<cap.hp*80||a.energy*100<cap.energy*65))
            if(start_economy_trip(a,EconomyGoal::tavern))return true;
        stop_economy_trip(a,time_+300);return true;
    }
    if(time_<trip.retry||time_%10!=a.id%10)return false;
    auto plan=decision(*this,a,sell_at);trip.retry=time_+50;
    if(plan.equip_item&&fight_view(combat_ref(a)).in_combat_until<=time_){
        auto*v=gear_.item(plan.equip_item);auto*d=items::definition(v->definition);
        items::Request equip{items::Action::equip,v->id,v->slot,int(d->slot),1,gear_.next_serial(own),gear_.inventory(own)->revision};
        if(item_request(a,equip)){++a.actions;return true;}
    }
    bool sell=false;if(auto*v=gear_.item(plan.sell_item)){
        auto*d=items::definition(v->definition);
        sell=material_count(a)>=sell_at||d->slot!=items::EquipSlot::none||d->family==items::Family::hide||
            d->family==items::Family::catalyst||actual_loot(*this,own,plan.sell_item)||a.gold<4;
    }
    bool return_lot=false;
    for(auto&[id,l]:market_.listings())if(l.seller==own&&(l.state==items::ListingState::expired||l.state==items::ListingState::cancelled)){return_lot=true;break;}
    if((sell||plan.buy_listing||return_lot)&&start_economy_trip(a,EconomyGoal::market,sell?plan.sell_item:0))return true;
    // A distant actor can still rest at its nearby town; travel to the only
    // functioning tavern for an affordable upgrade when reasonably reachable.
    if(plan.wants_food)for(const auto&s:staff_stations())if(s.id==1001&&distance(a.pos,s.customer)<180)
        if(start_economy_trip(a,EconomyGoal::tavern))return true;
    return false;
}
void World::market_merchant(Actor&a){
    if(time_<merchant_next_||!market_access(a).allowed)return;
    merchant_next_=time_+10;
    auto own=owner(a);const auto&resolver=tick_wallets_?*tick_wallets_:empty_resolver;
    // Old expired stock is returned exactly once; no replacement merchandise.
    for(const auto&[id,l]:market_.listings())if(l.seller==own&&
       (l.state==items::ListingState::expired||l.state==items::ListingState::cancelled)){
        if(market_request(a,request_for(*this,own,items::MarketAction::claim,id),resolver))return;
    }
    // Finite real purse pays for actual resource/loot listings. Counterparty
    // coins are transferred by the same Market request that players use.
    for(const auto&[id,l]:market_.listings())if(l.state==items::ListingState::active&&l.seller!=own&&l.market==market_room){
        const auto*v=gear_.escrow_item(id);if(!v)continue;const auto*d=items::definition(v->definition);
        const int cap=material(d->family)?std::max(1,d->grade*2):retail(*v);
        if(l.unit_price>cap||l.unit_price>a.gold)continue;
        int n=std::min(l.remaining,a.gold/l.unit_price);
        if(n>0&&gear_.can_grant(own,v->definition,v->quality,n,v->affixes)&&market_request(a,request_for(*this,own,items::MarketAction::buy,id,v->id,n,l.unit_price),resolver))return;
    }
    // The actual finite weapon stock goes into escrow only on arrival.
    if(auto*inv=gear_.inventory(own))for(auto id:inv->bag)if(auto*v=gear_.item(id)){
        auto*d=items::definition(v->definition);
        if(v->starter||d->slot==items::EquipSlot::none)continue;
        if(market_request(a,request_for(*this,own,items::MarketAction::list,0,id,1,retail(*v),list_ttl),resolver))return;
    }
}
}
