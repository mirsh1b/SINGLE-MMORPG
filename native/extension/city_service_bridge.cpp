#include "world_bridge.hpp"
namespace godot {
Dictionary WorldBridge::service_status()const{
    Dictionary d;
    auto& p=world_.people()[0];auto id=world_.service_near(p);const auto&r=world_.ledger();
    auto* s=r.station(id);if(!s)return d;
    const auto a=r.account(1);d["station"]=int(id);d["kind"]=int(s->kind);
    d["staff_name"]=id==1001?String::utf8("Лисса"):id==1003?String::utf8("Рун"):String::utf8("Место у стола");
    d["open"]=s->kind==mmo::services::Kind::rest||world_.station_open(id);
    int day=(8*60+int(world_.tick_count()/60%1440))%1440;
    auto hour=String::num_int64(day/60).pad_zeros(2)+":"+String::num_int64(day%60).pad_zeros(2);
    d["hours"]=hour+" · "+(id==1001?"08:00–23:00":id==1003?"09:00–18:00":"24:00");
    d["gold"]=p.gold;d["food"]=world_.bag_food(p);d["bank"]=a.bank;d["stock"]=s->stock;d["price"]=s->price;d["resting"]=a.rest_station!=0;
    d["serial"]=int64_t(r.next_serial(1));return d;
}
int WorldBridge::service_action(int station,int action,int amount,int64_t serial){
    using A=mmo::services::Action;
    if(!started_||action<0||action>int(A::consume_food)||serial<=0)return int(mmo::services::Code::unavailable);
    return int(world_.player_service(action==int(A::consume_food)?0:station,A(action),amount,uint64_t(serial)).code);
}
}
