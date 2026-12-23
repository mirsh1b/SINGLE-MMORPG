#include "world.hpp"
#include "../services/save.hpp"
#include "../items/compat.hpp"
#include <algorithm>
namespace mmo {
void World::start_services(){
    using namespace services;
    for(const auto& info:staff_stations()){
        if(info.id!=1001&&info.id!=1003)continue;
        Station s;s.id=info.id;s.kind=info.id==1001?Kind::vendor:Kind::bank;s.staff_id=info.actor_id;s.position=info.customer;
        if(info.id==1003)s.position=(info.staff+info.customer)*.5;
        if(s.kind==Kind::vendor){s.price=2;s.stock=72;}s.open=false;ledger_.add_station(s);
    }
    for(const auto& room:terrain_.interiors())if(room.type==Facility::tavern){
        Station s;s.id=1002;s.kind=Kind::rest;s.position={room.stop_x+.5,room.stop_y+.5};
        for(auto [x,y]:room.seats)s.seats.push_back({x+.5,y+.5});
        s.capacity=int(s.seats.size());ledger_.add_station(std::move(s));
    }
}
uint32_t World::service_near(const Actor& a)const{
    const auto account=ledger_.account(a.id);if(account.rest_station)return account.rest_station;
    for(const auto& [id,s]:ledger_.stations())if(s.kind!=services::Kind::rest&&distance(a.pos,s.position)<=1.6)return id;
    if(const auto*s=ledger_.station(1002))for(auto pos:s->seats)if(distance(a.pos,pos)<=services::seat_reach)return s->id;
    return 0;
}
services::Result World::service(Actor&a,uint32_t station,services::Action action,int amount,uint64_t serial){
    const auto*s=ledger_.station(station);Actor* staff=nullptr;
    if(s&&s->kind!=services::Kind::rest){
        ledger_.set_open(station,station_open(station));
        for(auto& employee:people_)if(employee.id==s->staff_id){staff=&employee;break;}
    }
    services::Request request{station,action,amount,serial};
    if(action==services::Action::buy_food&&gear_.inventory(owner(a)))
        return items::buy_food(gear_,ledger_,a,staff,owner(a),request,time_);
    if(action==services::Action::consume_food&&gear_.inventory(owner(a)))return eat_bag(a,request);
    auto r=ledger_.execute(a,staff,{station,action,amount,serial},time_);
    if(r&&!r.replay&&action==services::Action::begin_rest){a.way.clear();a.cursor=0;a.velocity={};}
    return r;
}
services::Result World::player_service(uint32_t station,services::Action a,int n,uint64_t serial){
    return service(people_[0],station,a,n,serial);
}
std::string World::service_checkpoint()const{return services::encode(ledger_,people_,time_);}
bool World::restore_services(std::string_view blob){return services::decode(blob,ledger_,people_,time_);}
bool World::load_personal_wallet(std::string_view blob){return ledger_.import_profile(people_[0],blob);}
std::string World::personal_wallet()const{return ledger_.export_profile(1);}
}
