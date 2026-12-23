#include "../../native/core/world.hpp"
#include "../../native/services/ledger.hpp"
#include "../../native/services/save.hpp"
#include <cassert>
#include <algorithm>
#include <climits>
#include <iostream>
#include <limits>
#include <string>
using namespace mmo;
using namespace mmo::services;

static Actor actor(uint32_t id,Vec pos,int gold=10){
    Actor a;a.id=id;a.pos=pos;a.gold=gold;auto s=stats(a.job,a.level);a.hp=s.hp;a.energy=s.energy;
    return a;
}
static Ledger setup(){
    Ledger l;
    Station vendor;vendor.id=1001;vendor.kind=Kind::vendor;vendor.staff_id=2;vendor.position={10,10};
    vendor.price=3;vendor.stock=5;assert(l.add_station(vendor));
    Station bank;bank.id=1003;bank.kind=Kind::bank;bank.staff_id=3;bank.position={20,20};
    assert(l.add_station(bank));
    Station rest;rest.id=1002;rest.kind=Kind::rest;rest.position={31,31};rest.capacity=30;
    for(int i=0;i<30;++i)rest.seats.push_back({31.+(i%6)*2,31.+(i/6)*2});
    assert(l.add_station(rest));assert(!l.add_station(rest));return l;
}
static Result do_it(Ledger&l,Actor&a,Actor*staff,uint32_t id,Action action,int n=1,uint64_t tick=0){
    return l.execute(a,staff,{id,action,n,l.next_serial(a.id)},tick);
}
int main(){
    Ledger l=setup();
    auto a=actor(1,{10,9}),seller=actor(2,{10,11}),banker=actor(3,{20,19}),npc=actor(4,{10,9});
    Request r{1001,Action::buy_food,2,1};
    assert(l.execute(a,&seller,r,0));assert(a.gold==4&&seller.gold==16&&l.account(1).food==2&&l.station(1001)->stock==3);
    auto repeat=l.execute(a,&seller,r,0);assert(repeat&&repeat.replay&&a.gold==4&&seller.gold==16);
    r.amount=1;assert(l.execute(a,&seller,r,0).code==Code::stale);
    assert(do_it(l,a,&seller,1001,Action::buy_food,2).code==Code::insufficient_gold);
    assert(do_it(l,a,&seller,1001,Action::buy_food,-1).code==Code::invalid_amount);
    assert(do_it(l,a,&banker,1001,Action::buy_food).code==Code::invalid_staff);
    seller.pos={10,30};assert(do_it(l,a,&seller,1001,Action::buy_food).code==Code::invalid_staff);seller.pos={10,11};
    a.pos={200,100};assert(do_it(l,a,&seller,1001,Action::buy_food).code==Code::too_far);a.pos={10,9};
    assert(l.set_open(1001,false));assert(do_it(l,a,&seller,1001,Action::buy_food).code==Code::unavailable);
    assert(l.set_open(1001,true));
    assert(do_it(l,npc,&seller,1001,Action::buy_food,3));
    assert(npc.gold==1&&seller.gold==25&&l.station(1001)->stock==0);
    assert(do_it(l,a,&seller,1001,Action::buy_food).code==Code::insufficient_stock);
    assert(a.gold==4&&l.account(1).food==2);
    a.energy=10;a.hp=50;
    assert(do_it(l,a,nullptr,0,Action::consume_food));assert(a.energy==30&&a.hp==65&&l.account(1).food==1);
    a.pos={20,21};
    assert(do_it(l,a,&banker,1003,Action::deposit,3));
    assert(a.gold==1&&l.account(1).bank==3);
    assert(do_it(l,a,&banker,1003,Action::deposit,2).code==Code::insufficient_gold);
    assert(do_it(l,a,&banker,1003,Action::withdraw,4).code==Code::insufficient_bank);
    assert(do_it(l,a,&banker,1003,Action::withdraw,1));assert(a.gold==2&&l.account(1).bank==2);
    a.gold=INT_MAX;assert(do_it(l,a,&banker,1003,Action::withdraw,1).code==Code::overflow);
    a.gold=2;assert(l.account(1).bank==2&&banker.gold==10);
    // No fraud via altered ID, duplicate stale serial, or wrong profession.
    const auto prior=l.account(1).last;assert(l.execute(a,&banker,prior,0).replay);
    r={1003,Action::withdraw,1,1};assert(l.execute(a,&banker,r,0).code==Code::stale);
    assert(do_it(l,a,&seller,1003,Action::withdraw).code==Code::invalid_staff);
    assert(a.gold==2&&l.account(1).bank==2);
    // All thirty visible seats are reserved individually, and no "rest through wall".
    a.pos={30.4,31};assert(do_it(l,a,nullptr,1002,Action::begin_rest,1,50).code==Code::too_far);
    a.pos={31,31};a.velocity={};
    assert(do_it(l,a,nullptr,1002,Action::begin_rest,1,50));
    npc.pos=a.pos;assert(do_it(l,npc,nullptr,1002,Action::begin_rest,1,50).code==Code::full);
    assert(l.advance_rest(a,59)&&a.hp==65&&a.energy==30);
    assert(l.advance_rest(a,60)&&a.hp==67&&a.energy==33);
    assert(l.advance_rest(a,60)&&a.hp==67&&a.energy==33);
    const auto seats=l.station(1002)->seats;
    std::vector<Actor> clients;
    for(int i=1;i<30;++i){
        clients.push_back(actor(10+i,seats[size_t(i)]));
        assert(do_it(l,clients.back(),nullptr,1002,Action::begin_rest,1,60));
    }
    assert(l.station(1002)->occupants==30);
    a.velocity={1,0};assert(!l.advance_rest(a,70)&&l.station(1002)->occupants==29);
    assert(do_it(l,npc,nullptr,1002,Action::begin_rest,1,70));
    assert(l.station(1002)->occupants==30&&l.station(1002)->seat_actors[0]==4);
    l.stop_rest(npc);for(auto&c:clients)l.stop_rest(c);
    assert(l.station(1002)->occupants==0);
    a.velocity={};assert(do_it(l,a,nullptr,1002,Action::begin_rest,1,70));
    assert(l.advance_rest(a,85)&&a.hp==69);
    std::vector<Actor> actors{a,seller,banker,npc};
    const auto checkpoint=encode(l,actors,85);
    Ledger restored=setup();
    auto loaded=actors;std::reverse(loaded.begin(),loaded.end());
    for(auto&v:loaded){v.gold=0;v.hp=1;v.energy=0;}
    assert(decode(checkpoint,restored,loaded,100));
    auto&returned=loaded.back();
    assert(returned.id==1&&returned.gold==2&&returned.hp==69&&returned.energy==36);
    assert(restored.account(1).food==1&&restored.account(1).bank==2&&restored.station(1001)->stock==0);
    assert(restored.station(1002)->occupants==1&&restored.account(1).rest_seat==0);
    assert(restored.advance_rest(returned,104)&&returned.hp==69);
    assert(restored.advance_rest(returned,105)&&returned.hp==71&&returned.energy==39);
    assert(restored.execute(returned,nullptr,restored.account(1).last,105).replay);
    assert(restored.station(1002)->occupants==1);
    const auto before=encode(restored,loaded,105);
    auto broken=checkpoint;broken.replace(broken.find(" 1\n"),3," 9\n");
    assert(!decode(broken,restored,loaded,105));assert(encode(restored,loaded,105)==before);
    broken=checkpoint;broken.replace(broken.find("1001 0 0 1"),10,"1001 0 -1 1");
    assert(!decode(broken,restored,loaded,105));assert(encode(restored,loaded,105)==before);
    assert(!decode(checkpoint+"TRAILING",restored,loaded,105));assert(encode(restored,loaded,105)==before);
    std::string truncated=checkpoint.substr(0,checkpoint.size()-4);
    assert(!decode(truncated,restored,loaded,105)&&encode(restored,loaded,105)==before);
    returned.pos={1,1};assert(decode(checkpoint,restored,loaded,0));
    assert(restored.account(1).rest_station==0&&restored.station(1002)->occupants==0);
    assert(restored.account(1).bank==2&&returned.gold==2);
    assert(decode("",restored,loaded,0));
    returned.pos={31,31};assert(do_it(restored,returned,nullptr,1002,Action::begin_rest,1,0));
    assert(restored.set_open(1002,false));assert(restored.station(1002)->occupants==0);
    // Multiplication bounds do not overflow even with malicious order quantities.
    Ledger expensive;
    Station v;v.id=1;v.kind=Kind::vendor;v.staff_id=2;v.position={10,10};v.price=INT_MAX;v.stock=INT_MAX;
    assert(expensive.add_station(v));auto buyer=actor(5,{10,10},INT_MAX);seller.pos={10,10};
    assert(do_it(expensive,buyer,&seller,1,Action::buy_food,2).code==Code::overflow);
    assert(do_it(expensive,buyer,&seller,1,Action::buy_food).code==Code::overflow);
    assert(buyer.gold==INT_MAX&&expensive.station(1)->stock==INT_MAX);
    std::cout<<"service purchases, bank, replay, 30 physical seats, restore and corruption checks: PASS\n";
}
