#include "../combat/classes.hpp"
#include "world_bridge.hpp"
#include "../regions/progression.hpp"
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/dictionary.hpp>
#include <algorithm>
namespace godot {
void WorldBridge::_bind_methods(){
    ClassDB::bind_method(D_METHOD("market_near"),&WorldBridge::market_near);
    ClassDB::bind_method(D_METHOD("market_state"),&WorldBridge::market_state);
    ClassDB::bind_method(D_METHOD("market_action","action","payload"),&WorldBridge::market_action);
    ClassDB::bind_method(D_METHOD("arena_state"),&WorldBridge::arena_state);
    ClassDB::bind_method(D_METHOD("arena_join"),&WorldBridge::arena_join);
    ClassDB::bind_method(D_METHOD("arena_cancel"),&WorldBridge::arena_cancel);

    ClassDB::bind_method(D_METHOD("combat_state"),&WorldBridge::combat_state);
    ClassDB::bind_method(D_METHOD("combat_select","target"),&WorldBridge::combat_select);
    ClassDB::bind_method(D_METHOD("combat_cycle"),&WorldBridge::combat_cycle);
    ClassDB::bind_method(D_METHOD("combat_auto"),&WorldBridge::combat_auto);
    ClassDB::bind_method(D_METHOD("combat_cast","skill"),&WorldBridge::combat_cast);
    ClassDB::bind_method(D_METHOD("loot_claim","id","life"),&WorldBridge::loot_claim);

    ClassDB::bind_method(D_METHOD("ranking_stats"),&WorldBridge::ranking_stats);
    ClassDB::bind_method(D_METHOD("inventory_state"),&WorldBridge::inventory_state);
    ClassDB::bind_method(D_METHOD("inventory_action","action","payload"),&WorldBridge::inventory_action);
    ClassDB::bind_method(D_METHOD("resident_traits","id"),&WorldBridge::resident_traits);
    ClassDB::bind_method(D_METHOD("character_slots"),&WorldBridge::character_slots);
    ClassDB::bind_method(D_METHOD("create_slot","slot","name","job"),&WorldBridge::create_slot);
    ClassDB::bind_method(D_METHOD("enter_slot","slot"),&WorldBridge::enter_slot);
    ClassDB::bind_method(D_METHOD("leave_slot"),&WorldBridge::leave_slot);
    ClassDB::bind_method(D_METHOD("player_name"),&WorldBridge::player_name);
    ClassDB::bind_method(D_METHOD("snapshot"),&WorldBridge::snapshot);
    ClassDB::bind_method(D_METHOD("restore_snapshot","data"),&WorldBridge::restore_snapshot);
    ClassDB::bind_method(D_METHOD("choose_class","job"),&WorldBridge::choose_class);
    ClassDB::bind_method(D_METHOD("advance","seconds","direction","interact"),&WorldBridge::advance);
    ClassDB::bind_method(D_METHOD("travel","goal"),&WorldBridge::travel);
    ClassDB::bind_method(D_METHOD("service_status"),&WorldBridge::service_status);
    ClassDB::bind_method(D_METHOD("service_action","station","action","amount","serial"),&WorldBridge::service_action);
    ClassDB::bind_method(D_METHOD("technique"),&WorldBridge::technique);
    ClassDB::bind_method(D_METHOD("cooldown"),&WorldBridge::cooldown);
    ClassDB::bind_method(D_METHOD("terrain"),&WorldBridge::terrain);
    ClassDB::bind_method(D_METHOD("regions"),&WorldBridge::regions);
    ClassDB::bind_method(D_METHOD("creatures_near","position","radius"),&WorldBridge::creatures_near);
    ClassDB::bind_method(D_METHOD("actors"),&WorldBridge::actors);
    ClassDB::bind_method(D_METHOD("landmarks"),&WorldBridge::landmarks);
    ClassDB::bind_method(D_METHOD("fine_terrain"),&WorldBridge::fine_terrain);
    ClassDB::bind_method(D_METHOD("surfaces"),&WorldBridge::surfaces);
    ClassDB::bind_method(D_METHOD("zone_at","position"),&WorldBridge::zone_at);
    ClassDB::bind_method(D_METHOD("buildings"),&WorldBridge::buildings);
    ClassDB::bind_method(D_METHOD("interiors"),&WorldBridge::interiors);
    ClassDB::bind_method(D_METHOD("preview_route","goal"),&WorldBridge::preview_route);
    ClassDB::bind_method(D_METHOD("ticks"),&WorldBridge::ticks);
}
bool WorldBridge::choose_class(int job){
    if(started_||job<0||job>2)return false;
    world_.select(mmo::Job(job));if(!world_.use_profile(0,mmo::Job(job)))return false;started_=true;return true;
}
void WorldBridge::advance(double delta,Vector2 steer,bool action){
    if(!started_)return;
    pending_action_|=action;
    accumulated_+=std::clamp(delta,0.,.5);
    while(accumulated_+1e-8>=mmo::World::step_seconds){
        world_.command({{steer.x,steer.y},pending_action_});pending_action_=false;
        world_.tick([this](auto id){return inactive_wallet(id);});accumulated_-=mmo::World::step_seconds;
    }
}
bool WorldBridge::travel(Vector2 goal){return started_&&world_.go_to({goal.x,goal.y});}
bool WorldBridge::technique(){return started_&&world_.player_technique();}
int WorldBridge::cooldown()const{
    const auto t=world_.tick_count(),ready=world_.people()[0].ready_at;
    return ready<=t?0:int((ready-t+9)/10);
}
PackedByteArray WorldBridge::terrain()const {
    PackedByteArray b;b.resize(mmo::W*mmo::H);
    const auto& data=world_.terrain().bytes();
    std::copy(data.begin(),data.end(),b.ptrw());return b;
}
PackedByteArray WorldBridge::regions()const {
    PackedByteArray b;b.resize(mmo::W*mmo::H);
    for(int y=0;y<mmo::H;++y)for(int x=0;x<mmo::W;++x)b.set(y*mmo::W+x,int(world_.terrain().region(x,y)));
    return b;
}
PackedFloat32Array WorldBridge::actors()const {
    constexpr int stride=18;const auto& a=world_.people();
    PackedFloat32Array out;out.resize(a.size()*stride);float *p=out.ptrw();
    for(const auto&x:a){
        const auto st=mmo::stats(x);
        const float row[stride]={float(x.id),float(int(x.job)),float(x.pos.x),float(x.pos.y),float(x.direction),
            float(mmo::distance(x.velocity,{})),float(x.level),float(x.hp),float(st.hp),float(x.energy),float(st.energy),
            float(x.xp),float(mmo::combat::xp_to_next(x.level)),float(x.gold),float(world_.material_count(x)),float(int(x.intent)),float(x.actions),float(x.target)};
        std::copy(row,row+stride,p);p+=stride;
    }return out;
}
Array WorldBridge::landmarks()const {
    Array result;
    for(const auto&s:world_.terrain().landmarks()){
        Dictionary d; d["name"]=String::utf8(s.name);auto pos=mmo::local(s.x,s.y);d["position"]=Vector2(pos.x,pos.y);
        d["region"]=int(s.region);d["kind"]=int(s.kind);result.append(d);
    }return result;
}
PackedByteArray WorldBridge::fine_terrain()const{
    const auto& data=world_.terrain().fine_bytes();PackedByteArray b;b.resize(int(data.size()));
    std::copy(data.begin(),data.end(),b.ptrw());return b;
}
PackedByteArray WorldBridge::surfaces()const{
    auto data=world_.terrain().surfaces();PackedByteArray a;a.resize(data.size());
    std::copy(data.begin(),data.end(),a.ptrw());return a;
}
Dictionary WorldBridge::zone_at(Vector2 p)const{
    const int x=int(p.x)/mmo::SCALE,y=int(p.y)/mmo::SCALE;
    auto b=world_.terrain().region(x,y);auto entry=mmo::rule(mmo::growth_zone(b,x,y));
    Dictionary d;d["name"]=String::utf8(entry.name);d["min_level"]=entry.low;d["max_level"]=entry.high;
    d["disputed"]=mmo::disputed(b,x,y);return d;
}
Array WorldBridge::buildings()const{
    Array a;for(auto u:world_.terrain().buildings()){
        Dictionary d; d["x"]=u.x;d["y"]=u.y;d["w"]=u.w;d["h"]=u.h;d["style"]=u.style;a.append(d);
    }return a;
}
Array WorldBridge::interiors()const{
    Array result;
    for(const auto& room:world_.terrain().interiors()){
        Dictionary d;
        d["id"]=room.id;d["type"]=int(room.type);
        d["x"]=room.x;d["y"]=room.y;d["w"]=room.w;d["h"]=room.h;
        d["door"]=Vector2(room.door_x+.5,room.door_y+.5);
        d["stop"]=Vector2(room.stop_x+.5,room.stop_y+.5);
        Array props;
        for(const auto& p:room.furnishing){
            Dictionary item;item["x"]=p.x;item["y"]=p.y;item["w"]=p.w;item["h"]=p.h;
            item["kind"]=int(p.kind);props.append(item);
        }
        d["furnishing"]=props;
        PackedVector2Array seats;
        for(auto [x,y]:room.seats)seats.append(Vector2(x+.5,y+.5));
        d["seats"]=seats;result.append(d);
    }
    return result;
}
PackedVector2Array WorldBridge::preview_route(Vector2 goal)const{
    PackedVector2Array v;const auto from=world_.people()[0].pos;
    auto path=world_.terrain().path(from,{goal.x,goal.y});if(path.empty())return v;
    v.append(Vector2(from.x,from.y));for(auto p:path)v.append(Vector2(p.x,p.y));return v;
}
int64_t WorldBridge::ticks()const{return world_.tick_count();}
}
