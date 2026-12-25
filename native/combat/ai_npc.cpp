#include "ai_internal.hpp"
namespace mmo::combat::ai {
namespace {
using namespace detail;
bool mob_available(const Unit&u,const Unit&v,const Context&c){
    return alive(v)&&v.fighter.ref.kind==Kind::creature&&u.fighter.space==v.fighter.space&&
           !c.ground.protected_zone(v.fighter.space,position(v.fighter))&&
           v.phase!=Phase::return_home&&v.phase!=Phase::recover;
}
bool opponent_available(const Unit&u,const Unit&v,const Context&c){
    // Nonzero spaces are actual authorized arena encounters in M5 P0.
    // Arena membership and faction consent are checked by the same Rules
    // as resolver; a resident never turns an overworld neighbor into PvP.
    if(u.fighter.space!=0)
        return alive(v)&&u.fighter.ref!=v.fighter.ref&&u.fighter.space==v.fighter.space&&
               v.fighter.ref.kind!=Kind::creature&&c.rules.permission(u.fighter,v.fighter,false);
    return mob_available(u,v,c);
}
const Unit* farm_pick(const Unit&u,const Context&c,const Personality&p){
    struct Candidate{const Unit* v;double cost;};std::vector<Candidate> choices;
    for(auto* candidate:c.senses.creatures()){
        const auto& v=*candidate;
        if(!mob_available(u,v,c)||v.species<0||v.species>7)continue;
        const int gap=v.fighter.level-u.fighter.level;
        if(gap>maximum_level_gap(p)||gap< -7)continue;
        // A periodic hunt roll should not undo a long trip to a resource
        // or town. Nearby prey is still an opportunity, hits still override.
        const double range=distance(position(u.fighter),position(v.fighter));
        if(u.on_site_trip&&range>1200)continue;
        if(profile(v.species).elite&&p.bravery<70)continue;
        auto [crowd,allies]=c.senses.crowd_around(v,u);
        if(profile(v.species).elite&&allies<1&&gap>=0)continue;
        // Distance and level dominate, individual greed/exploration/caution/
        // actual party affiliation change ranking rather than fake NPC loot.
        double score=range/100.*(1.05-p.exploring*.004);
        score+=std::max(0,gap)*(3.+p.caution*.04-p.bravery*.025);
        score-=v.fighter.level*(p.greed*.012+p.farming*.008);
        score+=crowd*(1.5+p.caution*.023)-allies*(p.sociability*.04);
        if(range>1200)score+=v.pursuers*(2.+p.caution*.06);
        if(profile(v.species).elite)score+=3.+p.caution*.08-p.greed*.035;
        choices.push_back({&v,score});
    }
    std::sort(choices.begin(),choices.end(),[](auto&a,auto&b){
        return a.cost==b.cost?a.v->fighter.ref<b.v->fighter.ref:a.cost<b.cost;});
    for(size_t i=0;i<std::min<size_t>(4,choices.size());i++){
        auto* t=choices[i].v;
        Point q;
        if(attack_position(u,*t,c,std::max(60,u.fighter.reach_centi*8/10),q))return t;
    }
    return nullptr;
}
bool cast_best(Brain&b,const Unit&u,const Unit&t,Decision&d,const Context&c){
    struct Choice{const AbilityDef* def;int score;};std::vector<Choice> order;
    for(auto id:u.skills){
        auto* a=c.rules.ability(id);if(!a||!ability_allowed(u,t,c,*a))continue;
        if(a->target==TargetMode::friendly||a->target==TargetMode::party_area)continue;
        int score=a->damage_bp;
        if(a->effect==EffectKind::interrupt&&t.state.cast.active)score+=30000;
        else if(a->effect==EffectKind::interrupt&&a->damage_bp==0)continue;
        if(a->target==TargetMode::self){
            if(health(u)>48)continue;
            if(a->heal_bp||a->effect==EffectKind::guard||a->effect==EffectKind::shield)score+=20000;
            else continue;
        }
        if(score>0)order.push_back({a,score});
    }
    std::sort(order.begin(),order.end(),[](auto&a,auto&z){return a.score==z.score?a.def->id<z.def->id:a.score>z.score;});
    for(auto&a:order)if(choose_cast(b,u,t,d,c,*a.def))return true;
    return false;
}
}
Decision npc_policy(Brain&b,const Unit&u,const Context&c){
    using namespace detail;
    initialize(b,u,c.tick);Decision d;d.move=MoveMode::peaceful;d.speed=u.speed;
    if(!alive(u)||u.fighter.ref.kind!=Kind::npc||u.assigned_service){
        b.target={};b.phase=Phase::peaceful;stop_attacks(b,u,d);return d;
    }
    const bool arena=u.fighter.space!=0;
    Personality p=personality(c.world_seed,u.fighter.ref.id);
    const int hp=health(u),ep=energy(u);
    auto* target=c.senses.find(b.target);
    if(target&&!opponent_available(u,*target,c))target=nullptr;
    // Defensive response is driven only by real resolver hit events.
    const Unit* attacker=nullptr;int64_t danger=0;
    for(auto&th:b.threat){
        auto* v=c.senses.find(th.actor);
        if(v&&opponent_available(u,*v,c)&&(th.value>danger||(th.value==danger&&attacker&&v->fighter.ref<attacker->fighter.ref))){
            attacker=v;danger=th.value;
        }
    }
    if(attacker&&(!target||attacker->fighter.ref==target->fighter.ref||
       danger*100>threat_value(b,target->fighter.ref)*120))target=attacker;
    if(!arena&&(hp<=retreat_hp_percent(p)||ep<=recover_energy_percent(p))){
        b.phase=Phase::retreat;b.target={};b.had_goal=false;
        stop_attacks(b,u,d);d.move=MoveMode::recover;return d;
    }
    if(!arena&&!target&&u.goods>=sell_threshold(p)){
        b.phase=Phase::peaceful;stop_attacks(b,u,d);d.move=MoveMode::trade;return d;
    }
    if(arena&&!target){
        for(auto* candidate:c.senses.nearby(u.fighter.space,position(u.fighter),12000))
            if(opponent_available(u,*candidate,c)){target=candidate;break;}
    }
    if(!arena&&!target&&u.available_for_farm&&c.tick>=b.next_plan){
        // When gathering has no openings, reconsider hunting after a short
        // personal pause. Stagger scans and keep them sparse during travel.
        b.next_plan=c.tick+(u.on_site_trip?45+u.fighter.ref.id%31:12+u.fighter.ref.id%14);
        bool prefer=prefers_farm(p,c.tick,hp,ep);
        // Existing real party may coordinate; no party is ever created here.
        if(u.fighter.party&&p.sociability>55)for(auto*n:c.senses.nearby(u.fighter.space,position(u.fighter),1200)){
            if(n->fighter.party!=u.fighter.party||n->fighter.ref==u.fighter.ref)continue;
            auto* v=c.senses.find(n->desired_target);
            if(v&&mob_available(u,*v,c)&&v->fighter.level<=u.fighter.level+maximum_level_gap(p)){target=v;break;}
        }
        if(!target&&prefer)target=farm_pick(u,c,p);
    }
    if(!target){b.phase=Phase::peaceful;b.target={};b.had_goal=false;stop_attacks(b,u,d);if(arena)d.move=MoveMode::hold;return d;}
    if(b.target!=target->fighter.ref){b.target=target->fighter.ref;b.had_goal=false;b.blocked_since=0;b.last_motion_check=0;b.last_position=position(u.fighter);b.last_progress_tick=c.tick;}
    d.desired_target=b.target;
    Point safe;
    if(p.caution>=30&&dodge(u,c,safe)){
        if(u.state.cast.active)request(b,u,d,CommandKind::Cancel);
        d.move=MoveMode::evade;d.goal=safe;b.phase=Phase::fight;return d;
    }
    engage(b,u,*target,d,c);
    if(u.state.cast.active){d.move=MoveMode::hold;b.phase=Phase::fight;return d;}
    if(cast_best(b,u,*target,d,c)){b.phase=Phase::fight;return d;}
    const bool ranged=u.fighter.reach_centi>250;
    const auto dist=distance(position(u.fighter),position(target->fighter));
    bool ready=dist<=u.fighter.reach_centi&&hostile(u,*target,c)&&visible(u,*target,c);
    if(ready&&(!ranged||dist>=u.fighter.reach_centi*.44)){
        b.phase=Phase::fight;d.move=MoveMode::hold;b.had_goal=false;b.blocked_since=0;return d;
    }
    if(!b.last_motion_check||c.tick>=b.last_motion_check+5){
        b.last_motion_check=c.tick;Point q;
        b.had_goal=attack_position(u,*target,c,u.fighter.reach_centi*(ranged?82:68)/100,q);
        if(b.had_goal){b.planned_goal=q;b.blocked_since=0;}
        else if(!b.blocked_since)b.blocked_since=c.tick?c.tick:1;
    }
    if(!b.had_goal){
        if(b.blocked_since&&c.tick>=b.blocked_since+20){
            b.target={};b.phase=Phase::peaceful;b.next_plan=c.tick+100;
            stop_attacks(b,u,d);d.move=arena?MoveMode::hold:MoveMode::peaceful;return d;
        }
        d.move=MoveMode::hold;return d;
    }
    if(b.phase!=Phase::chase||distance(b.last_position,position(u.fighter))>=10){
        b.last_position=position(u.fighter);b.last_progress_tick=c.tick;
    }else if(c.tick>=b.last_progress_tick+25){
        b.target={};b.phase=Phase::peaceful;b.next_plan=c.tick+115;b.had_goal=false;
        stop_attacks(b,u,d);d.move=arena?MoveMode::hold:MoveMode::peaceful;return d;
    }
    b.phase=Phase::chase;d.move=MoveMode::seek;d.goal=b.planned_goal;return d;
}
}
