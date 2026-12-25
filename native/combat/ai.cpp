#include "ai_internal.hpp"
#include "ai_pack.hpp"
namespace mmo::combat::ai {
namespace {
using namespace detail;
const Unit* select_threat(Brain&b,const Unit&u,const Context&c,const MobProfile&m){
    const Unit* best=nullptr;int64_t score=-1;
    auto* current=c.senses.find(b.target);
    if(current&&mob_target_eligible(u,*current,c,m)){best=current;score=threat_value(b,current->fighter.ref);}
    std::vector<Threat> entries=b.threat;
    std::sort(entries.begin(),entries.end(),[](auto&a,auto&z){return a.value==z.value?a.actor<z.actor:a.value>z.value;});
    for(auto&e:entries){
        auto* candidate=c.senses.find(e.actor);
        if(!candidate||!mob_target_eligible(u,*candidate,c,m))continue;
        if(!best||e.actor==best->fighter.ref||e.value*100>score*(m.ranged?130:120)){
            best=candidate;score=e.value;
        }
    }
    return best;
}
Decision returning(Brain&b,const Unit&u,const Context&c,const MobProfile&m){
    Decision d;d.move=MoveMode::return_home;d.goal=u.home;d.speed=m.speed;
    if(b.phase!=Phase::recover)stop_attacks(b,u,d);
    b.target={};b.assist_leader={};b.threat.clear();b.phase=Phase::return_home;b.had_goal=false;
    if(distance(position(u.fighter),u.home)<=25){
        b.phase=Phase::recover;d.move=MoveMode::hold;d.reached_home=!b.recovery_announced;b.recovery_announced=true;
        if(health(u)>=100){b.phase=Phase::patrol;b.guard_used=false;b.recovery_announced=false;d.move=MoveMode::patrol;b.next_scan=c.tick+15;}
    }
    return d;
}
}
Decision mob_policy(Brain& b,const Unit&u,const Context&c){
    using namespace detail;
    initialize(b,u,c.tick);Decision d;d.move=MoveMode::patrol;
    if(!alive(u)||u.fighter.ref.kind!=Kind::creature||u.species<0||u.species>7){d.move=MoveMode::hold;stop_attacks(b,u,d);return d;}
    const auto& m=profile(u.species);d.speed=m.speed;
    if(b.phase==Phase::return_home||b.phase==Phase::recover)return returning(b,u,c,m);
    const int leash=std::min(m.leash_cap,u.roam+m.leash_bonus);
    if(distance(position(u.fighter),u.den_center)>leash||c.ground.protected_zone(u.fighter.space,position(u.fighter)))
        return returning(b,u,c,m);
    auto* target=select_threat(b,u,c,m);
    if(b.assist_leader){
        auto* shared=assist_victim(u,b.assist_leader,c,m);
        const bool direct=target&&threat_value(b,target->fighter.ref)>0;
        if(!shared){
            b.assist_leader={};
            if(!direct)return returning(b,u,c,m);
        }else if(direct&&target->fighter.ref!=shared->fighter.ref){
            // Direct damage/taunt is real individual threat; break the
            // support assignment rather than dragging an uninvolved leader.
            b.assist_leader={};
        }else target=shared;
    }
    if(!target&&b.target)return returning(b,u,c,m);
    if(!target&&c.tick>=b.next_scan){
        b.next_scan=c.tick+5;
        if(m.hostile)for(auto* candidate:c.senses.nearby(u.fighter.space,position(u.fighter),m.aggro)){
            if(mob_target_eligible(u,*candidate,c,m)&&visible(u,*candidate,c)){target=candidate;break;}
        }
        if(!target)target=recruit_assistant(b,u,c,m);
    }
    if(!target){b.phase=Phase::patrol;return d;}
    if(b.target!=target->fighter.ref){
        b.target=target->fighter.ref;b.phase=Phase::alert;b.alert_until=c.tick+3;
        b.blocked_since=0;b.had_goal=false;b.last_motion_check=0;b.last_position=position(u.fighter);b.last_progress_tick=c.tick;
        // A new real target never inherits the preceding autoattack/cast.
        stop_attacks(b,u,d,false);
        d.move=MoveMode::hold;d.desired_target=b.target;return d;
    }
    if(b.phase==Phase::alert&&c.tick<b.alert_until){d.move=MoveMode::hold;d.desired_target=b.target;return d;}
    engage(b,u,*target,d,c);
    if(u.state.cast.active){b.phase=Phase::fight;d.move=MoveMode::hold;return d;}
    Point refuge;
    if(m.avoid_cast&&dodge(u,c,refuge)&&distance(refuge,u.den_center)<=leash){
        b.phase=Phase::fight;d.move=MoveMode::evade;d.goal=refuge;return d;
    }
    double dist=distance(position(u.fighter),position(target->fighter));
    const bool close=dist<=m.reach&&visible(u,*target,c);
    const bool too_near=m.ranged&&dist<m.reach*.48;
    auto seek=[&](){
        if(b.phase!=Phase::chase||distance(b.last_position,position(u.fighter))>=10){
            b.last_position=position(u.fighter);b.last_progress_tick=c.tick;
        }else if(c.tick>=b.last_progress_tick+20)return returning(b,u,c,m);
        b.phase=Phase::chase;d.move=MoveMode::seek;d.goal=b.planned_goal;return d;
    };
    if(auto* anchor=formation_anchor(u,*target,c,m)){
        // A real wing attempts a lateral attack position before casting.
        // Fall back to the existing attack behaviour if terrain forbids it.
        if(!has_effect(u.state,EffectKind::root,c.tick)&&!has_effect(u.state,EffectKind::stun,c.tick)&&
           (!flank_point(*target,*anchor,m,position(u.fighter))||!close)){
            if(!b.last_motion_check||c.tick>=b.last_motion_check+5){
                Point q;
                if(flank_position(u,*target,*anchor,c,m,q)){
                    b.last_motion_check=c.tick;b.had_goal=true;b.planned_goal=q;b.blocked_since=0;
                    return seek();
                }
                // Failed flanks are not failed pursuits. If already in range,
                // hold a bounded retry delay, otherwise let normal pathing try.
                if(close&&!too_near)b.last_motion_check=c.tick;
                b.had_goal=false;
            }else if(b.had_goal&&flank_point(*target,*anchor,m,b.planned_goal))return seek();
        }
    }
    auto cast=[&](SkillId id){
        auto* a=c.rules.ability(id);return a&&choose_cast(b,u,*target,d,c,*a);
    };
    if(u.species==6&&!b.guard_used&&health(u)<50&&m.extra){
        if(cast(m.extra)){
            if(!u.fighter.moving)b.guard_used=true;
            b.phase=Phase::fight;return d;
        }
    }
    if(u.species==3&&dist>=400&&m.extra&&cast(m.extra)){b.phase=Phase::fight;return d;}
    if(u.species==7&&health(u)<35&&m.extra&&cast(m.extra)){b.phase=Phase::fight;return d;}
    if(m.special&&cast(m.special)){b.phase=Phase::fight;return d;}
    if(close&&!too_near){b.blocked_since=0;b.had_goal=false;b.phase=Phase::fight;d.move=MoveMode::hold;return d;}
    // Cache candidate path goals five ticks, preventing one A* per frame.
    if(!b.last_motion_check||c.tick>=b.last_motion_check+5){
        Point q;
        b.last_motion_check=c.tick;
        b.had_goal=attack_position(u,*target,c,m.ranged?m.reach*8/10:m.reach*7/10,q)&&
                   distance(q,u.den_center)<=leash;
        if(b.had_goal){b.planned_goal=q;b.blocked_since=0;}
        else if(!b.blocked_since)b.blocked_since=c.tick?c.tick:1;
    }
    if(!b.had_goal){
        if(b.blocked_since&&c.tick>=b.blocked_since+15)return returning(b,u,c,m);
        d.move=MoveMode::hold;return d;
    }
    return seek();
}
}
