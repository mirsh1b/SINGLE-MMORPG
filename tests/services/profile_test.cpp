#include "../../native/services/ledger.hpp"
#include "../../native/core/world.hpp"
#include <cassert>
#include <iostream>
using namespace mmo;
using namespace mmo::services;
static Actor actor(uint32_t id,Vec p,int gold=10){
    Actor a;a.id=id;a.gold=gold;a.pos=p;a.hp=120;a.energy=60;return a;
}
static Result req(Ledger&l,Actor&a,Actor*staff,uint32_t station,Action action,int quantity=1){
    return l.execute(a,staff,{station,action,quantity,l.next_serial(a.id)},0);
}
int main(){
    Ledger l;Station vendor;vendor.id=1001;vendor.kind=Kind::vendor;vendor.staff_id=2;vendor.position={10,10};vendor.price=3;vendor.stock=10;assert(l.add_station(vendor));
    Station bank;bank.id=1003;bank.kind=Kind::bank;bank.staff_id=3;bank.position={20,20};assert(l.add_station(bank));
    Station rest;rest.id=1002;rest.kind=Kind::rest;rest.position={30,30};rest.capacity=1;rest.seats={{30,30}};assert(l.add_station(rest));
    auto hero=actor(1,{10,9}),seller=actor(2,{10,11}),banker=actor(3,{20,19}),npc=actor(4,{10,9});
    assert(req(l,hero,&seller,1001,Action::buy_food,2));assert(req(l,npc,&seller,1001,Action::buy_food));
    hero.pos={20,21};assert(req(l,hero,&banker,1003,Action::deposit,3));
    hero.pos={30,30};assert(req(l,hero,nullptr,1002,Action::begin_rest));
    assert(l.account(1).bank==3&&l.account(1).food==2&&l.station(1002)->occupants==1);
    auto slotA=l.export_profile(1);
    assert(!slotA.empty()&&l.export_profile(4).empty());
    // Invalid profiles cannot release the occupied seat or change the prior personal account.
    for(const auto&bad:{"SINGLE_PROFILE 2\n3 2 3 3 1002 1 0\nEND",
                       "SINGLE_PROFILE 1\n-3 2 3 3 1002 1 0\nEND",
                       "SINGLE_PROFILE 1\n3 -2 3 3 1002 1 0\nEND",
                       "SINGLE_PROFILE 1\n3 2 -1 3 1002 1 0\nEND",
                       "SINGLE_PROFILE 1\n3 2 3 99 1002 1 0\nEND",
                       "SINGLE_PROFILE 1\n3 2 3 3 1002 1 99\nEND",
                       "SINGLE_PROFILE 1\n3 2 0 3 1002 1 0\nEND",
                       "SINGLE_PROFILE 1\n3 2 3 3 1002 1 0\nEND extra"}){
        assert(!l.import_profile(hero,bad));assert(l.export_profile(1)==slotA&&l.station(1002)->occupants==1);
    }
    assert(!l.import_profile(npc,slotA)&&l.account(4).food==1);
    // Load empty alternate slot; only roster owns the new purse.
    int old_gold=hero.gold,staff_gold=seller.gold;
    assert(l.import_profile(hero,"")&&l.account(1).bank==0&&l.account(1).food==0&&l.next_serial(1)==1);
    assert(hero.gold==old_gold&&l.station(1002)->occupants==0&&l.station(1001)->stock==7);
    hero.gold=10;hero.pos={10,9};
    assert(req(l,hero,&seller,1001,Action::buy_food));assert(l.account(1).food==1);
    const auto slotB=l.export_profile(1);
    assert(slotB!=slotA&&l.station(1001)->stock==6&&seller.gold==staff_gold+3);
    hero.gold=old_gold;
    assert(l.import_profile(hero,slotA)&&l.account(1).bank==3&&l.account(1).food==2&&l.next_serial(1)==4);
    assert(l.account(1).rest_station==0&&l.station(1002)->occupants==0);
    auto receipt=l.account(1).last;assert(l.execute(hero,nullptr,receipt,0).replay);
    assert(l.station(1002)->occupants==0);
    hero.pos={20,21};assert(req(l,hero,&banker,1003,Action::withdraw,3));
    assert(hero.gold==4&&l.account(1).bank==0);
    slotA=l.export_profile(1);
    assert(l.import_profile(hero,slotB)&&l.account(1).food==1&&l.account(1).bank==0);
    assert(l.import_profile(hero,slotA)&&l.account(1).food==2&&l.account(1).bank==0);
    assert(l.account(4).food==1&&l.station(1001)->stock==6&&seller.gold==staff_gold+3);
    std::cout<<"profile slots keep personal bank/food/receipts separate, preserve stock/NPCs and release physical seats: PASS\n";
}
