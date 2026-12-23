#include "../native/core/world.hpp"
#include <cassert>
#include <chrono>
#include <iostream>
using namespace mmo;
using namespace mmo::items;
static int total_gold(const World&w){int total=0;for(auto&a:w.people())total+=a.gold+w.ledger().account(a.id).bank;return total;}
static MarketRequest req(World&w,Actor&a,MarketAction action,ListingId listing=0,ItemId item=0,int qty=0,int price=0,uint64_t ttl=0){
    auto owner=w.owner(a);auto*v=w.market().listing(listing);auto*inv=w.gear().inventory(owner);
    return {action,listing,item,qty,price,w.market().next_serial(owner),inv?inv->revision:0,v?v->revision:0,ttl};
}
int main(){
    World w(8,52);assert(w.use_profile(0,Job::warrior));
    const int initial=total_gold(w);assert(initial==280);
    Vec customer{};for(auto&s:w.staff_stations())if(s.id==1004){customer=s.customer;assert(w.terrain().clear(s.staff)&&w.terrain().clear(s.customer));}
    assert(customer.x>0&&!w.market_access(w.player()).allowed);
    // Naturally walking existing merchant, actual inventory stock and starting purse.
    for(int k=0;k<1000&&!w.station_open(1004);++k)w.tick();
    assert(w.station_open(1004)&&w.staff_present(1004));
    for(int k=0;k<60;++k)w.tick();
    assert(w.market().listings().size()>=3);
    int gear_offers=0;for(auto&[id,l]:w.market().listings())if(l.seller==npc(4)&&l.state==ListingState::active){
        auto*v=w.gear().escrow_item(id);assert(v&&v->owner==npc(4));++gear_offers;
    }
    assert(gear_offers>=3);
    // Physically acquire typed resource from actual starter node.
    int quarry=-1;for(size_t i=0;i<sites().size();++i)if(std::string(sites()[i].name)=="Каменный двор")quarry=int(i);
    assert(quarry>=0);Vec resource=local(sites()[quarry].x,sites()[quarry].y);
    assert(w.go_to(resource));
    for(int k=0;k<1800&&distance(w.player().pos,resource)>.2;++k)w.tick();
    assert(distance(w.player().pos,resource)<.4&&w.player().hp>0);
    int old=w.resource_stock(quarry);
    for(int k=0;k<3;++k){w.command({{},true});w.tick();for(int j=0;j<20;++j)w.tick();}
    assert(w.material_count(w.player())>=1&&w.player().goods==0);
    assert(w.resource_stock(quarry)<=old);
    ItemId loot=0;for(auto id:w.gear().inventory(w.owner(w.player()))->bag)if(auto*v=w.gear().item(id))if(definition(v->definition)->family==Family::ore){loot=id;break;}
    assert(loot);
    // Outside market, actual item cannot be posted. Route through real door.
    auto qty=w.gear().item(loot)->qty;
    assert(w.market_request(w.player(),req(w,w.player(),MarketAction::list,0,loot,qty,1,1000)).code==MarketCode::forbidden);
    assert(w.go_to(customer));
    for(int k=0;k<1800&&distance(w.player().pos,customer)>.4;++k)w.tick();
    assert(w.market_access(w.player()).allowed);
    int wallet=w.player().gold;
    auto sale=w.market_request(w.player(),req(w,w.player(),MarketAction::list,0,loot,qty,1,1000));
    assert(sale&&w.gear().escrow_item(sale.listing));
    for(int k=0;k<250&&w.market().listing(sale.listing)->state==ListingState::active;++k)w.tick();
    assert(w.market().listing(sale.listing)->state==ListingState::sold&&w.player().gold==wallet+qty);
    // Finite currency across supply and real vendor purchase/sale, no old phantom goods.
    assert(total_gold(w)==initial&&w.market().valid(w.gear()));
    const auto saved=w.market_checkpoint();World copy=w;
    assert(!saved.empty()&&copy.restore_market(saved)&&copy.market_checkpoint()==saved);
    auto corrupt=saved;corrupt.replace(corrupt.find("SINGLE_ECONOMY 2"),16,"SINGLE_ECONOMY 9");
    assert(!copy.restore_market(corrupt)&&copy.market_checkpoint()==saved);
    // Actual natural resident action after more game ticks, not scripted NPC transactions.
    int sold_npc=0;
    for(int k=0;k<12000;++k)w.tick();
    for(auto&[id,listing]:w.market().listings())if(listing.seller>=5&&listing.seller<=9&&listing.state==ListingState::sold)++sold_npc;
    int foods=0,upgrades=0;for(size_t i=1;i<w.people().size();++i){
        auto&a=w.people()[i];foods+=w.bag_food(a);
        if(auto*inv=w.gear().inventory(w.owner(a)))for(auto id:inv->equipped)if(auto*v=w.gear().item(id))upgrades+=!v->starter;
    }
    int purchased_food=72-w.ledger().station(1001)->stock;int consumed_food=purchased_food-foods;
    assert(total_gold(w)==initial&&w.market().valid(w.gear())&&sold_npc>0);
    std::cout<<"Food purchased="<<purchased_food<<" consumed="<<consumed_food<<"\n";
    for(size_t i=1;i<w.people().size();++i)std::cout<<"NPC "<<w.people()[i].id<<" gold="<<w.people()[i].gold<<" lv="<<w.people()[i].level<<" material="<<w.material_count(w.people()[i])<<"\n";
    std::cout<<"World market: real resident merchant, typed gather, actual player sale and "<<sold_npc<<" autonomous NPC sold listings, "<<foods<<" food in bags, "<<upgrades<<" nonstarter equipped; "<<total_gold(w)<<" conserved gold. PASS\n";
}
