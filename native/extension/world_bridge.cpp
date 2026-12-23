#include "world_bridge.hpp"
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/dictionary.hpp>
#include <algorithm>
namespace godot {
void WorldBridge::_bind_methods(){
    ClassDB::bind_method(D_METHOD("choose_class","job"),&WorldBridge::choose_class);
    ClassDB::bind_method(D_METHOD("advance","seconds","direction","interact"),&WorldBridge::advance);
    ClassDB::bind_method(D_METHOD("travel","goal"),&WorldBridge::travel);
    ClassDB::bind_method(D_METHOD("terrain"),&WorldBridge::terrain);
    ClassDB::bind_method(D_METHOD("regions"),&WorldBridge::regions);
    ClassDB::bind_method(D_METHOD("actors"),&WorldBridge::actors);
    ClassDB::bind_method(D_METHOD("landmarks"),&WorldBridge::landmarks);
    ClassDB::bind_method(D_METHOD("ticks"),&WorldBridge::ticks);
}
bool WorldBridge::choose_class(int job){
    if(started_||job<0||job>2)return false;
    world_.select(mmo::Job(job));started_=true;return true;
}
void WorldBridge::advance(double delta,Vector2 steer,bool action){
    if(!started_)return;
    pending_action_|=action;
    accumulated_+=std::clamp(delta,0.,.5);
    while(accumulated_+1e-8>=mmo::World::step_seconds){
        world_.command({{steer.x,steer.y},pending_action_});pending_action_=false;
        world_.tick();accumulated_-=mmo::World::step_seconds;
    }
}
bool WorldBridge::travel(Vector2 goal){return started_&&world_.go_to({goal.x,goal.y});}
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
        const auto st=mmo::stats(x.job,x.level);
        const float row[stride]={float(x.id),float(int(x.job)),float(x.pos.x),float(x.pos.y),float(x.direction),
            float(mmo::distance(x.velocity,{})),float(x.level),float(x.hp),float(st.hp),float(x.energy),float(st.energy),
            float(x.xp),float(x.level*60),float(x.gold),float(x.goods),float(int(x.intent)),float(x.actions),float(x.target)};
        std::copy(row,row+stride,p);p+=stride;
    }return out;
}
Array WorldBridge::landmarks()const {
    Array result;
    for(const auto&s:mmo::sites()){
        Dictionary d; d["name"]=String::utf8(s.name);d["position"]=Vector2(s.x+.5,s.y+.5);
        d["region"]=int(s.region);d["kind"]=int(s.kind);result.append(d);
    }return result;
}
int64_t WorldBridge::ticks()const{return world_.tick_count();}
}
