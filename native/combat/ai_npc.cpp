#include "ai_internal.hpp"
#include "classes.hpp"
namespace mmo::combat::ai {
namespace {
using namespace detail;
using characters::PlaySkills;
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
// A timely interrupt beats running. A late one only burns the cooldown.
bool counter(Brain&b,const Unit&u,const Unit&t,Decision&d,const Context&c,PlaySkills s,int delay){
    const auto& cast=t.state.cast;
    if(s.tactics<55||!cast.active||cast.automatic||cast.finish_tick<=c.tick)return false;
    auto* incoming=c.rules.ability(cast.ability);
    if(!incoming||!incoming->interruptible||cast.finish_tick-c.tick+delay>incoming->cast_ticks)return false;
    for(auto id:u.skills){
        auto* a=c.rules.ability(id);
        if(a&&a->effect==EffectKind::interrupt&&c.tick+a->cast_ticks<=cast.finish_tick&&
           choose_cast(b,u,t,d,c,*a))return true;
    }
    return false;
}
int cleanse_priority(const Unit&u,uint64_t tick){
    const EffectKind order[]={EffectKind::stun,EffectKind::root,EffectKind::silence,EffectKind::disarm,
                             EffectKind::slow,EffectKind::vulnerability,EffectKind::dot};
    for(int i=0;i<7;i++)if(has_effect(u.state,order[i],tick))return 7-i;
    return 0;
}
// Use real party membership or an actual shared fight. No synthetic party,
// cross-arena healing or unlimited awareness of other residents.
const Unit* support_target(const Unit&u,const Unit&t,const Context&c,PlaySkills s,bool wounded=true){
    if(u.fighter.space||s.teamwork<40||t.fighter.ref.kind!=Kind::creature)return nullptr;
    auto* ally=c.senses.find(t.desired_target);
    if(!ally||!alive(*ally)||ally->fighter.ref==u.fighter.ref||
       ally->fighter.ref.kind==Kind::creature||ally->fighter.space!=u.fighter.space)return nullptr;
    bool party=u.fighter.party&&u.fighter.party==ally->fighter.party;
    if(!party&&s.teamwork<70)return nullptr;
    if((wounded&&health(*ally)>s.teamwork*4/5)||!c.rules.permission(u.fighter,ally->fighter,true)||
       distance(position(u.fighter),position(ally->fighter))>460||!visible(u,*ally,c))return nullptr;
    return ally;
}
bool cast_best(Brain&b,const Unit&u,const Unit&t,Decision&d,const Context&c,PlaySkills s,int reserve){
    if(c.tick<u.state.gcd_ready||u.skills.empty())return false;
    // Less fluent rotations leave gaps between active skills. Autos still work.
    if(u.state.gcd_ready&&c.tick-u.state.gcd_ready<(100u-s.rotation)/9)return false;
    const auto* ally=support_target(u,t,c,s);
    const int hp=health(u),enemy_hp=health(t);
    const bool closing=distance(position(u.fighter),position(t.fighter))<u.fighter.reach_centi*.61;
    const Unit* best=nullptr;
    const AbilityDef* skill=nullptr;
    int top=0;
    auto choose=[&](const AbilityDef& a,const Unit& recipient,int score){
        if(score>top&&ability_allowed(u,recipient,c,a)){top=score;skill=&a;best=&recipient;}
    };
    auto incoming=[&](const Unit& recipient){
        return t.state.cast.active&&t.state.cast.finish_tick>c.tick&&t.state.cast.target==recipient.fighter.ref;
    };
    for(auto id:u.skills){
        auto* a=c.rules.ability(id);if(!a)continue;
        // Defensive actions respect M049's actual teamwork/permission and
        // rotation cadence. A high-HP ally may still need genuine cleansing
        // or protection from a currently targeted incoming attack.
        if(id==SkillId(ClassSkillId::warrior_cover)||id==SkillId(ClassSkillId::mage_cleanse)){
            auto help=[&](const Unit& recipient){
                int score=0;
                if(id==SkillId(ClassSkillId::mage_cleanse)){
                    int priority=cleanse_priority(recipient,c.tick);
                    if(priority)score=19500+priority*1000;
                }else if(!has_effect(recipient.state,EffectKind::guard,c.tick)&&
                         (incoming(recipient)||health(recipient)<=25+s.rotation/2)){
                    score=26000+(incoming(recipient)?1000:0);
                }
                choose(*a,recipient,score);
            };
            help(u);
            if(auto* recipient=support_target(u,t,c,s,false))help(*recipient);
            continue;
        }
        if(id==SkillId(ClassSkillId::ranger_dodge)){
            if(!has_effect(u.state,EffectKind::guard_once,c.tick)&&
               (incoming(u)||(hp<=35&&distance(position(u.fighter),position(t.fighter))<=t.fighter.reach_centi)))
                choose(*a,u,incoming(u)?26000:19000);
            continue;
        }
        const Unit* recipient=&t;
        int score=a->damage_bp;
        if(a->target==TargetMode::friendly||a->target==TargetMode::self){
            recipient=&u;
            if(a->target==TargetMode::friendly&&ally&&health(*ally)<hp)recipient=ally;
            if(recipient==&u&&hp>25+s.rotation/2)continue;
            if(a->effect==EffectKind::shield||a->effect==EffectKind::guard){
                if(has_effect(recipient->state,a->effect,c.tick))continue;
                score=26000;
            }else if(a->heal_bp)score=health(*recipient)<50?29000:21000;
            else continue;
        }else if(a->effect==EffectKind::threat){
            if(!ally||hp<55)continue;
            score=24000;
        }else{
            if(a->execute_below_bp&&int64_t(*t.fighter.hp)*10000<=int64_t(t.fighter.max_hp)*a->execute_below_bp)
                score=a->execute_damage_bp;
            // Keep enough energy to avoid a forced rest. Spend it to finish
            // a fight or save someone. Costs are rounded as in Battle::command.
            if(s.resources>=40&&enemy_hp>20&&u.fighter.resource){
                const int cost=int((int64_t(u.fighter.max_resource)*a->cost_bp+9999)/10000);
                if((*u.fighter.resource-cost)*100<=u.fighter.max_resource*reserve)continue;
            }
            if(a->effect==EffectKind::interrupt&&s.rotation>=55)continue;
            if(a->effect==EffectKind::vulnerability){
                if(s.rotation<65||enemy_hp<65||*t.fighter.hp<=3*u.fighter.base_damage||has_effect(t.state,a->effect,c.tick))continue;
                score=18000;
            }
            // Slow a pursuer to help a wounded ally escape even when the
            // ranger is already at a comfortable distance.
            if((a->effect==EffectKind::root||a->effect==EffectKind::slow)&&
               (ally||(closing&&s.tactics>=60))&&enemy_hp>25&&!has_effect(t.state,a->effect,c.tick))score=22000;
            if(s.rotation<35)score-=a->cast_ticks*1500;
        }
        choose(*a,*recipient,score);
    }
    return skill&&choose_cast(b,u,*best,d,c,*skill);
}
}
Decision npc_policy(Brain&b,const Unit&u,const Context&c){
    return detail::decide_npc(b,u,c,characters::play_skills(u.fighter.ref.id));
}
Decision detail::decide_npc(Brain&b,const Unit&u,const Context&c,characters::PlaySkills s){
    using namespace detail;
    initialize(b,u,c.tick);Decision d;d.move=MoveMode::peaceful;d.speed=u.speed;
    if(!alive(u)||u.fighter.ref.kind!=Kind::npc||u.assigned_service){
        b.target={};b.phase=Phase::peaceful;stop_attacks(b,u,d);return d;
    }
    const bool arena=u.fighter.space!=0;
    Personality p=personality(c.world_seed,u.fighter.ref.id);
    const int hp=health(u),ep=energy(u);
    const int delay=(100-s.reaction)/10;
    const int recovery=recover_energy_percent(p);
    const int reserve=(arena?0:recovery)+s.resources/8;
    auto* target=c.senses.find(b.target);
    if(target&&!opponent_available(u,*target,c))target=nullptr;
    // Take a break from hunting after an actual fight. If another hunter
    // killed distant prey on the way, keep the normal staggered search.
    if(!arena&&b.phase==Phase::fight&&b.target&&!target)
        b.next_plan=c.tick+5+(100-s.persistence);
    // Defensive response is driven only by real resolver hit events.
    const Unit* attacker=nullptr;int64_t danger=0;
    for(auto&th:b.threat){
        auto* v=c.senses.find(th.actor);
        if(v&&opponent_available(u,*v,c)&&(th.value>danger||(th.value==danger&&attacker&&v->fighter.ref<attacker->fighter.ref))){
            attacker=v;danger=th.value;
        }
    }
    // A tactician finishes a nearly defeated opponent instead of switching on every hit.
    const bool finish=target&&attacker&&s.tactics>=65&&health(*target)<=22&&
        distance(position(u.fighter),position(target->fighter))<=u.fighter.reach_centi&&visible(u,*target,c);
    if(attacker&&!finish&&(!target||danger*100>threat_value(b,target->fighter.ref)*120))target=attacker;
    if(!arena&&(hp<=retreat_hp_percent(p)||ep<=recovery)){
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
    // A break prevents starting a grind. Keep existing fights, return fire,
    // sales, recovery and arena opponents independent of the schedule.
    const auto routine=characters::leveling_routine(u.fighter.ref.id);
    if(!arena&&!target&&u.available_for_farm&&c.tick>=b.next_plan&&!routine.on_break(c.tick)){
        // Persistence changes repeat attempts, not XP or the chance of loot.
        // Preserve staggered, less frequent scans while on a gathering trip.
        const int interval=u.on_site_trip?45+u.fighter.ref.id%31:12+u.fighter.ref.id%14;
        b.next_plan=c.tick+interval*(150-s.persistence)/100;
        bool prefer=prefers_farm(p,c.tick,hp,ep,routine.pace);
        // Existing real party may coordinate; no party is ever created here.
        if(u.fighter.party&&s.teamwork*2+p.sociability>=150)for(auto*n:c.senses.nearby(u.fighter.space,position(u.fighter),1200)){
            if(!alive(*n)||n->fighter.party!=u.fighter.party||n->fighter.ref==u.fighter.ref)continue;
            auto* v=c.senses.find(n->desired_target);
            if(v&&mob_available(u,*v,c)&&v->fighter.level<=u.fighter.level+maximum_level_gap(p)){target=v;break;}
        }
        if(!target&&prefer)target=farm_pick(u,c,p);
    }
    if(!target){b.phase=Phase::peaceful;b.target={};b.had_goal=false;stop_attacks(b,u,d);if(arena)d.move=MoveMode::hold;return d;}
    if(b.target!=target->fighter.ref){
        b.target=target->fighter.ref;b.had_goal=false;b.blocked_since=0;b.last_motion_check=0;
        b.last_position=position(u.fighter);b.last_progress_tick=c.tick;
        // Choosing a distant hunting destination does not require waiting
        // motionless for a combat reaction. Close encounters do.
        const bool reacting=arena||attacker||distance(position(u.fighter),position(target->fighter))<=650;
        b.alert_until=c.tick+(reacting?delay:0);b.phase=Phase::alert;
        stop_attacks(b,u,d,false);
    }
    d.desired_target=b.target;
    if(b.phase==Phase::alert&&c.tick<b.alert_until){d.move=MoveMode::hold;return d;}
    // Finish an interrupt already in flight rather than cancelling it to dodge
    // the very same cast on the next tick.
    const auto& pending=u.state.cast;
    if(pending.active&&pending.target==b.target&&target->state.cast.active&&
       pending.finish_tick<=target->state.cast.finish_tick){
        auto* a=c.rules.ability(pending.ability);
        if(a&&a->effect==EffectKind::interrupt){d.move=MoveMode::hold;return d;}
    }
    if(counter(b,u,*target,d,c,s,delay)){b.phase=Phase::fight;return d;}
    Point safe;
    if((p.caution>=30||s.tactics>=60)&&dodge(u,c,safe,delay)){
        if(u.state.cast.active)request(b,u,d,CommandKind::Cancel);
        d.move=MoveMode::evade;d.goal=safe;b.phase=Phase::fight;return d;
    }
    engage(b,u,*target,d,c);
    if(u.state.cast.active){d.move=MoveMode::hold;b.phase=Phase::fight;return d;}
    if(cast_best(b,u,*target,d,c,s,reserve)){b.phase=Phase::fight;return d;}
    const bool ranged=u.fighter.reach_centi>250;
    const auto dist=distance(position(u.fighter),position(target->fighter));
    bool ready=dist<=u.fighter.reach_centi&&hostile(u,*target,c)&&visible(u,*target,c);
    if(ready&&(!ranged||target->fighter.reach_centi>=u.fighter.reach_centi||dist>=u.fighter.reach_centi*(.18+.004*s.positioning))){
        b.phase=Phase::fight;d.move=MoveMode::hold;b.had_goal=false;b.blocked_since=0;return d;
    }
    if(!b.last_motion_check||c.tick>=b.last_motion_check+8-s.positioning/16){
        b.last_motion_check=c.tick;Point q;
        b.had_goal=attack_position(u,*target,c,u.fighter.reach_centi*(ranged?60+s.positioning/3:55+s.positioning/4)/100,q);
        if(b.had_goal){b.planned_goal=q;b.blocked_since=0;}
        else if(!b.blocked_since)b.blocked_since=c.tick?c.tick:1;
    }
    if(!b.had_goal){
        if(b.blocked_since&&c.tick>=b.blocked_since+8+s.persistence/3){
            b.target={};b.phase=Phase::peaceful;b.next_plan=c.tick+30+2*(100-s.persistence);
            stop_attacks(b,u,d);d.move=arena?MoveMode::hold:MoveMode::peaceful;return d;
        }
        d.move=MoveMode::hold;return d;
    }
    if(b.phase!=Phase::chase||distance(b.last_position,position(u.fighter))>=10){
        b.last_position=position(u.fighter);b.last_progress_tick=c.tick;
    }else if(c.tick>=b.last_progress_tick+10+s.persistence/3){
        b.target={};b.phase=Phase::peaceful;b.next_plan=c.tick+30+2*(100-s.persistence);b.had_goal=false;
        stop_attacks(b,u,d);d.move=arena?MoveMode::hold:MoveMode::peaceful;return d;
    }
    b.phase=Phase::chase;d.move=MoveMode::seek;d.goal=b.planned_goal;return d;
}
}
