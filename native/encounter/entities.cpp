#include "rules.hpp"
#include <algorithm>
#include <cmath>

namespace mmo::encounter {
using namespace combat;
Encounter::Life& Encounter::ensure(Kind k,uint32_t id){return lives_[{k,id}];}
const Encounter::Life* Encounter::life(Kind k,uint32_t id)const{
    auto it=lives_.find({k,id});return it==lives_.end()?nullptr:&it->second;
}
Ref Encounter::actor_ref(const World&w,const Actor&a)const{
    Kind k=a.id==1?Kind::player:Kind::npc;uint32_t id=a.id==1?uint32_t(w.slot_id()):a.id;
    auto*l=life(k,id);return {k,id,l?l->generation:1};
}
Ref Encounter::player_ref(const World&w)const{return actor_ref(w,w.people()[0]);}
uint32_t Encounter::space(const World&w,const Actor&a)const{
    auto ref=actor_ref(w,a);auto*l=life(ref.kind,ref.id);return l?l->space:0;
}
void Encounter::initialize(World&w){
    for(auto&a:w.people_){
        auto r=actor_ref(w,a);auto& l=ensure(r.kind,r.id);l.home=a.pos;
    }
    for(auto&c:w.wildlife_.members_){
        auto& l=ensure(Kind::creature,c.id);
        l.home=c.home;l.hp=ai::monster_hp(c.kind,c.level);l.resource=0;
    }
}
std::vector<FighterView> Encounter::views(World&w){
    std::vector<FighterView> out;out.reserve(w.people_.size()+w.wildlife_.members_.size());
    for(auto&a:w.people_){
        auto r=actor_ref(w,a);
        auto&l=ensure(r.kind,r.id);
        if(!w.terrain_.clear(l.home))l.home=local(105,96);
        auto st=stats(a);auto p=centi(a.pos);
        auto* basic=class_auto(uint8_t(a.job));
        FighterView f;f.ref=r;f.space=l.space;f.x_centi=p.x;f.y_centi=p.y;f.job=uint8_t(a.job);f.level=a.level;
        f.hp=&a.hp;f.resource=&a.energy;f.max_hp=st.hp;f.max_resource=st.energy;f.base_damage=st.damage;
        f.armor=a.equipment.armor;f.reach_centi=int(std::lround(st.reach*100));f.moving=distance(a.velocity,{})>.03;
        if(basic){f.attack_ticks=basic->interval_ticks;f.auto_windup=basic->windup_ticks;f.auto_damage_bp=basic->damage_bp;}
        // Stable gear revision from actual equipped aggregate; rearranging a bag
        // does not invalidate casts, changing gear does.
        auto&b=a.equipment;
        f.stats_revision=uint64_t(mix(uint32_t(b.damage)*31u+uint32_t(b.armor)*73u+uint32_t(b.hp)*137u+
            uint32_t(b.mp)*193u+uint32_t(b.crit_bp)*251u+uint32_t(b.speed_bp)*337u));
        out.push_back(f);
    }
    for(auto&c:w.wildlife_.members_){
        auto&l=ensure(Kind::creature,c.id);const auto&m=ai::profile(c.kind);
        auto p=centi(c.pos);
        FighterView f;f.ref={Kind::creature,c.id,l.generation};f.space=l.space;f.x_centi=p.x;f.y_centi=p.y;f.level=c.level;
        f.hp=&l.hp;f.resource=&l.resource;f.max_hp=ai::monster_hp(c.kind,c.level);f.max_resource=0;
        f.base_damage=ai::monster_damage(c.level);f.armor=ai::monster_armor(c.kind,c.level);
        f.reach_centi=m.reach;f.attack_ticks=m.auto_period;f.auto_windup=m.auto_windup;f.auto_damage_bp=m.auto_damage_bp;
        f.moving=c.walking;out.push_back(f);
    }
    return out;
}
std::vector<FighterRead> Encounter::read(const World&w)const{
    std::vector<FighterRead> out;out.reserve(w.people().size()+w.wildlife().living().size());
    constexpr const char*names[]={"Герой","Лисса","Рун","Кай","Мира","Тарен","Брен","Ная","Альрик"};
    for(auto&a:w.people()){
        auto r=actor_ref(w,a);auto s=stats(a);
        std::string name=a.id<=9?names[a.id-1]:"Житель "+std::to_string(a.id);
        out.push_back({r,std::move(name),uint8_t(a.job),a.level,a.hp,s.hp,a.energy,s.energy,space(w,a),a.pos,a.hp>0});
    }
    for(auto&c:w.wildlife().living()){
        auto*l=life(Kind::creature,c.id);int cap=ai::monster_hp(c.kind,c.level),hp=l?l->hp:cap;
        out.push_back({{Kind::creature,c.id,l?l->generation:1},w.wildlife().species()[c.kind].name,
            255,c.level,hp,cap,l?l->resource:0,0,l?l->space:0,c.pos,hp>0});
    }
    return out;
}
SubmitCode Encounter::command(World&w,Actor&a,CommandKind kind,Ref target,SkillId id){
    auto r=actor_ref(w,a);auto&l=ensure(r.kind,r.id);
    l.serial=std::max(l.serial,battle_.view(r).last_serial);
    if(l.serial==UINT64_MAX)return SubmitCode::invalid;
    auto status=battle_.submit({r,target,++l.serial,kind,id});
    if(status==SubmitCode::queued&&(kind==CommandKind::AutoOn||kind==CommandKind::Cast))w.ledger_.stop_rest(a);
    return status;
}
SubmitCode Encounter::player_command(World&w,CommandKind kind,Ref target,SkillId id){
    return command(w,w.people_[0],kind,target,id);
}
bool Encounter::transfer(World&w,Actor&a,uint32_t target_space,Vec p,bool refill){
    if(!w.combat_clear(target_space,p)||(a.hp<=0&&!refill))return false;
    auto r=actor_ref(w,a);auto&l=ensure(r.kind,r.id);
    if(a.hp<=0&&l.generation==UINT32_MAX)return false;
    if(l.space!=target_space)battle_.clear_transient(r);else battle_.cancel_actions(r);
    motion_.erase(r);brains_.erase(r);
    if(a.hp<=0){battle_.retire(r);++l.generation;l.serial=0;}
    l.space=target_space;l.respawn_due=0;
    w.ledger_.stop_rest(a);a.way.clear();a.cursor=0;a.velocity={};a.target=-1;
    a.visiting_room=false;a.room_seat=-1;a.leave_room_at=0;a.work_station=0;
    a.pos=p;a.next_plan=w.time_+5;
    if(refill){auto st=stats(a);a.hp=st.hp;a.energy=st.energy;}
    if(a.id==1){pending_selection_={};w.command_={};}
    return true;
}
bool Encounter::profile_available(const World&w)const{
    auto r=player_ref(w);auto s=battle_.view(r);
    return w.people()[0].hp>0&&space(w,w.people()[0])==0&&!s.cast.active&&!s.auto_target&&s.in_combat_until<=w.tick_count();
}
void Encounter::activate_profile(World&w){
    auto r=player_ref(w);auto it=lives_.find({r.kind,r.id});
    if(it==lives_.end()){auto&l=ensure(r.kind,r.id);l.home=w.combat_clear(0,w.people_[0].pos)?w.people_[0].pos:local(105,96);}
}
void Encounter::leave_profile(World&w){
    auto r=player_ref(w);battle_.cancel_actions(r);motion_.erase(r);brains_.erase(r);pending_selection_={};
}
}
