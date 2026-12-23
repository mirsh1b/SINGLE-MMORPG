#include "ai_internal.hpp"
#include <limits>
namespace mmo::combat::ai::detail {
void initialize(Brain&b,const Unit&u,uint64_t tick){
    const Ref id=u.fighter.ref;
    if(b.owner!=id){
        b=Brain{};b.owner=id;b.last_position=position(u.fighter);
        b.next_scan=tick+id.id%5;b.next_plan=tick+id.id%17;b.last_progress_tick=tick;
    }
    if(u.state.last_serial<std::numeric_limits<uint64_t>::max())
        b.next_serial=std::max(b.next_serial,u.state.last_serial+1);
}
void request(Brain&b,const Unit&u,Decision&d,CommandKind kind,Ref target,SkillId skill){
    if(!u.fighter.ref||b.next_serial==0||b.next_serial==std::numeric_limits<uint64_t>::max())return;
    d.requests.push_back({u.fighter.ref,target,b.next_serial++,kind,skill});
}
void stop_attacks(Brain&b,const Unit&u,Decision&d,bool clear){
    if(u.state.cast.active)request(b,u,d,CommandKind::Cancel);
    if(u.state.auto_target)request(b,u,d,CommandKind::AutoOff);
    if(clear&&u.state.selected)request(b,u,d,CommandKind::Clear);
}
void engage(Brain&b,const Unit&u,const Unit&target,Decision&d,const Context&c){
    d.desired_target=target.fighter.ref;
    if(!hostile(u,target,c)||!visible(u,target,c))return;
    if(u.state.selected!=target.fighter.ref)request(b,u,d,CommandKind::Select,target.fighter.ref);
    if(u.state.auto_target!=target.fighter.ref)request(b,u,d,CommandKind::AutoOn,target.fighter.ref);
}
bool ability_allowed(const Unit&u,const Unit&t,const Context&c,const AbilityDef&a){
    if(u.state.cast.active||u.fighter.job!=a.job||u.fighter.level<a.level||
       c.tick<u.state.gcd_ready||c.tick<ready(u.state,a.id)||
       has_effect(u.state,EffectKind::stun,c.tick)||has_effect(u.state,EffectKind::silence,c.tick))return false;
    if(a.cost_bp&&(!u.fighter.resource||*u.fighter.resource<(int64_t(u.fighter.max_resource)*a.cost_bp+9999)/10000))return false;
    if(!c.rules.equipment(u.fighter,a))return false;
    if(a.target==TargetMode::self||a.target==TargetMode::party_area)return true;
    const auto dist=distance(position(u.fighter),position(t.fighter));
    const bool own_area=a.target==TargetMode::enemy_area&&a.range_centi==0;
    if(own_area)return hostile(u,t,c)&&dist<=a.radius_centi&&visible(u,t,c);
    if(a.target==TargetMode::friendly)return c.rules.permission(u.fighter,t.fighter,true)&&visible(u,t,c)&&dist<=a.range_centi;
    return hostile(u,t,c)&&visible(u,t,c)&&dist<=a.range_centi;
}
bool choose_cast(Brain&b,const Unit&u,const Unit&t,Decision&d,const Context&c,const AbilityDef&a){
    if(!ability_allowed(u,t,c,a))return false;
    if(u.fighter.moving&&!a.moving_cast&&a.cast_ticks){d.move=MoveMode::hold;return true;}
    Ref target=t.fighter.ref;
    if(a.target==TargetMode::self||a.target==TargetMode::party_area||
       (a.target==TargetMode::enemy_area&&!a.range_centi))target=u.fighter.ref;
    request(b,u,d,CommandKind::Cast,target,a.id);d.move=MoveMode::hold;return true;
}
}
