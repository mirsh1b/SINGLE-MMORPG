#include "../../native/items/compat.hpp"
#include "../../native/core/world.hpp"
#include <cassert>
#include <iostream>
using namespace mmo;
using namespace mmo::items;
static Actor actor(uint32_t id,Vec p,int purse){
    Actor a;a.id=id;a.gold=purse;a.hp=120;a.energy=60;a.pos=p;return a;
}
int main(){
    Ledger items;services::Ledger service;services::Station vendor;
    vendor.id=1001;vendor.kind=services::Kind::vendor;vendor.staff_id=2;vendor.position={10,10};
    vendor.price=2;vendor.stock=100;assert(service.add_station(vendor));
    auto hero=actor(1,{10,9},100),seller=actor(2,{10,11},10),npc_actor=actor(4,{10,9},100);
    auto owner=profile(1);assert(items.create_owner(owner,0));assert(items.create_owner(npc(4),0));
    // Existing legacy checkpoint, no duplicated food or gathered goods.
    assert(service.execute(hero,&seller,{1001,services::Action::buy_food,2,1},0));
    hero.goods=6;assert(migrate_legacy(items,service,hero,owner));
    assert(!hero.goods&&!service.account(1).food&&count_family(items,owner,Family::food)==2&&count_family(items,owner,Family::legacy_material)==6);
    auto before=encode(items);assert(migrate_legacy(items,service,hero,owner)&&encode(items)==before);
    services::Request r{1001,services::Action::buy_food,2,service.next_serial(1)};
    auto stock=service.station(1001)->stock,oldGold=hero.gold,sellerGold=seller.gold;
    auto buy=buy_food(items,service,hero,&seller,owner,r,1);
    assert(buy&&!buy.replay&&hero.gold==oldGold-4&&seller.gold==sellerGold+4&&service.station(1001)->stock==stock-2);
    assert(service.account(1).food==0&&count_family(items,owner,Family::food)==4);
    before=encode(items);assert(buy_food(items,service,hero,&seller,owner,r,1).replay&&encode(items)==before);
    while(items.grant(owner,def_id(Family::ore,1),Quality::common,50)){}
    // Full inventory still accepts available room in its actual food stack.
    assert(buy_food(items,service,hero,&seller,owner,{1001,services::Action::buy_food,16,service.next_serial(1)},2));
    assert(count_family(items,owner,Family::food)==20&&!service.account(1).food);
    oldGold=hero.gold;sellerGold=seller.gold;stock=service.station(1001)->stock;before=encode(items);
    r={1001,services::Action::buy_food,1,service.next_serial(1)};
    assert(buy_food(items,service,hero,&seller,owner,r,2).code==services::Code::full);
    assert(hero.gold==oldGold&&seller.gold==sellerGold&&service.station(1001)->stock==stock&&encode(items)==before&&!service.account(1).food);
    assert(buy_food(items,service,hero,&seller,owner,r,2).replay);
    // New legacy migration with nowhere to store preserves *both* old counters.
    assert(service.execute(npc_actor,&seller,{1001,services::Action::buy_food,1,1},0));
    npc_actor.goods=3;
    while(items.grant(npc(4),def_id(Family::wood,1),Quality::common,50)){}
    before=encode(items);
    assert(!migrate_legacy(items,service,npc_actor,npc(4))&&encode(items)==before&&npc_actor.goods==3&&service.account(4).food==1);
    // Multiple partial stacks and capacity are respected.
    Ledger split;assert(split.create_owner(profile(0),0,false));
    assert(split.grant(profile(0),def_id(Family::food,1),Quality::common,20));
    auto id=split.inventory(profile(0))->bag[0];
    assert(split.request(profile(0),0,1,{Action::split,id,0,1,10,1,split.inventory(profile(0))->revision}));
    for(int i=0;i<28;++i)assert(split.grant(profile(0),def_id(Family::ore,1),Quality::common,50));
    assert(split.can_grant_many(profile(0),def_id(Family::food,1),Quality::common,20));
    assert(split.grant_many(profile(0),def_id(Family::food,1),Quality::common,20));
    assert(count_family(split,profile(0),Family::food)==40&&!split.can_grant_many(profile(0),def_id(Family::food,1),Quality::common,1));
    assert(items.valid()&&split.valid());
    std::cout<<"legacy food/goods exactly-once, real food sale/price/stock/replay, full bag atomic, multi-stack capacity: PASS\n";
}
