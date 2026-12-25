#include "battle_internal.hpp"

namespace mmo::combat {
using namespace detail;
void Battle::apply_effect(EffectKind k,uint16_t duration,int bp,const Impact&i,Frame&f,const Rules&){
    if(k==EffectKind::none)return;
    auto*t=f.find(i.target);if(!t||*t->hp<=0)return;
    if(k==EffectKind::threat){
        if(t->ref.kind==Kind::creature)emit(EventKind::threat,i.source,i.target,i.skill,i.serial,bp,RejectReason::none,k);
        // No forced target against playerlike/PvP.
        return;
    }
    if(k==EffectKind::interrupt)return; // interrupt precedence already resolved before damage.
    auto&s=states_[i.target];
    if(k==EffectKind::cleanse_one){
        constexpr EffectKind order[]={EffectKind::stun,EffectKind::root,EffectKind::silence,EffectKind::disarm,
            EffectKind::slow,EffectKind::vulnerability,EffectKind::dot};
        for(auto kind:order){
            auto it=std::find_if(s.effects.begin(),s.effects.end(),[&](auto&e){return e.kind==kind;});
            if(it!=s.effects.end()){s.effects.erase(it);emit(EventKind::status,i.source,i.target,i.skill,i.serial,1,RejectReason::none,k);return;}
        }
        return;
    }
    if(!duration)return;
    Status next{k,i.source,last_tick_+duration,0,bp,0,i.skill};
    if(k==EffectKind::shield)next.amount=scale(t->max_hp,bp);
    if(k==EffectKind::dot){next.amount=scale(i.base_damage,bp);next.next_tick=last_tick_+10;}
    auto it=std::find_if(s.effects.begin(),s.effects.end(),[&](auto&e){return e.kind==k;});
    if(it!=s.effects.end()){
        // One strongest effect/category, no exponential stacking. A weaker
        // reapplication cannot renew a stronger effect behind its owner.
        if(k==EffectKind::shield?next.amount<it->amount:next.bp<it->bp)return;
        *it=next;
    }else s.effects.push_back(next);
    emit(EventKind::status,i.source,i.target,i.skill,i.serial,next.amount?next.amount:bp,RejectReason::none,k);
}
void Battle::resolve_impacts(Frame&f,const Rules&rules){
    std::vector<Impact> impacts;
    auto make=[&](Ref source,Ref target,const Pending&p,const AbilityDef&d){
        Impact i;i.source=source;i.target=target;i.skill=p.ability;i.serial=p.serial;i.base_damage=p.base_damage;
        i.damage_bp=d.damage_bp;i.heal_bp=d.heal_bp;i.effect=d.effect;i.duration=d.effect_ticks;i.bp=d.effect_bp;
        // Collection sees the common pre-impact state; neither source order
        // nor another same-tick hit can activate an execute retroactively.
        if(d.execute_below_bp){
            const auto* victim=f.find(target);
            if(victim&&int64_t(*victim->hp)*10000<=int64_t(victim->max_hp)*d.execute_below_bp)
                i.damage_bp=d.execute_damage_bp;
        }
        i.second=d.second_effect;i.second_duration=d.second_ticks;i.second_bp=d.second_bp;
        impacts.push_back(i);
    };
    for(auto[ref,a]:f.fighters){
        auto&s=states_[ref];if(!s.cast.active||s.cast.finish_tick>last_tick_||*a->hp<=0)continue;
        auto&p=s.cast;AbilityDef auto_def{};
        const AbilityDef* d=nullptr;
        if(p.automatic){auto_def.target=TargetMode::enemy;auto_def.range_centi=p.auto_range;auto_def.damage_bp=p.auto_damage_bp;d=&auto_def;}
        else d=rules.ability(p.ability);
        if(p.fixed_aim){
            if(!d){emit(EventKind::cast_cancel,ref,p.target,p.ability,p.serial,0,RejectReason::unknown_ability);s.cast={};continue;}
            const auto telegraph=spatial::expand(p.fixed_aim,d->target,ref,p.finish_tick);
            const auto footprint=spatial::footprint(telegraph);
            auto center=*a;center.x_centi=footprint.center.x;center.y_centi=footprint.center.y;
            const auto selection=spatial::resolve(telegraph,*a,f.nearby(center,footprint.range_centi),last_tick_,rules);
            if(!selection){
                emit(EventKind::cast_cancel,ref,p.target,p.ability,p.serial,0,selection.reason);s.cast={};continue;
            }
            for(const auto& target:selection.targets)make(ref,target,p,*d);
            continue; // normal batch consumes the completed pending cast once
        }
        auto*t=f.find(p.target);
        auto reason=RejectReason::unknown_ability;
        if(d){
            const bool own_area=d->target==TargetMode::enemy_area&&d->range_centi==0;
            reason=own_area?RejectReason::none:check_target(*a,t,rules,friendly(d->target),d->range_centi);
        }
        if(reason!=RejectReason::none||!d||!t){
            emit(EventKind::cast_cancel,ref,p.target,p.ability,p.serial,0,reason);
            s.cast={};continue;
        }
        if(d->target==TargetMode::party_area||d->target==TargetMode::enemy_area){
            const bool help=d->target==TargetMode::party_area;
            int n=0;
            for(auto*v:f.nearby(*t,d->radius_centi)){
                if(help&&v->ref!=a->ref&&(!a->party||a->party!=v->party))continue;
                if(check_target(*a,v,rules,help,0,false)!=RejectReason::none)continue;
                make(ref,v->ref,p,*d);if(++n>=d->max_targets)break;
            }
        }else make(ref,p.target,p,*d);
    }
    // A real timed periodic effect: does not depend on camera; consent/space
    // are rechecked. The application previously passed range/LOS.
    for(auto[ref,a]:f.fighters){
        if(*a->hp<=0)continue;
        auto&s=states_[ref];
        for(auto&e:s.effects)if(e.kind==EffectKind::dot&&e.next_tick<=last_tick_&&e.end_tick>=last_tick_){
            e.next_tick=last_tick_+10;
            auto*source=f.find(e.source);
            if(!source||*source->hp<=0||source->space!=a->space||!rules.permission(*source,*a,false))continue;
            Impact i;i.source=e.source;i.target=ref;i.skill=e.ability;i.base_damage=e.amount;i.damage_bp=10000;
            i.from_cast=false;impacts.push_back(i);
        }
    }
    std::sort(impacts.begin(),impacts.end(),[](const Impact&a,const Impact&b){
        return std::tie(a.source,a.target,a.skill,a.serial,a.from_cast)<std::tie(b.source,b.target,b.skill,b.serial,b.from_cast);
    });

    // Same-tick interrupts are accepted against the same pre-impact state.
    // Two mutually interrupting abilities both execute; they cannot create a
    // cyclic cancellation depending on container order.
    std::set<Ref> interrupted;
    for(auto&i:impacts){
        const bool interrupt=i.effect==EffectKind::interrupt||i.second==EffectKind::interrupt||
                             i.effect==EffectKind::stun||i.second==EffectKind::stun;
        if(!interrupt)continue;
        i.interrupt_accepted=true;
        auto&s=states_[i.target];if(!s.cast.active)continue;
        auto*d=s.cast.automatic?nullptr:rules.ability(s.cast.ability);
        if(d&&!d->interruptible)continue;
        interrupted.insert(i.target);
        emit(EventKind::cast_cancel,i.target,s.cast.target,s.cast.ability,s.cast.serial,0,RejectReason::interrupted);
        s.cast={};
    }
    impacts.erase(std::remove_if(impacts.begin(),impacts.end(),[&](auto&i){
        return i.from_cast&&interrupted.count(i.source)&&!i.interrupt_accepted;
    }),impacts.end());
    for(auto[ref,a]:f.fighters){auto&s=states_[ref];if(s.cast.active&&s.cast.finish_tick<=last_tick_)s.cast={};}

    struct Total {int64_t damage=0,heal=0,left_damage=0,left_heal=0;Ref killer{};SkillId kill_skill=0;uint64_t kill_serial=0;};
    std::map<Ref,Total> totals;
    for(auto&i:impacts){
        auto*t=f.find(i.target);if(!t||*t->hp<=0)continue;
        auto&s=states_[i.target];
        if(i.damage_bp>0&&i.base_damage>0){
            int raw=std::max(1,scale(i.base_damage,i.damage_bp)-t->armor);
            raw=scale(raw,10000+std::min(100000,magnitude(s,EffectKind::vulnerability,last_tick_)));
            raw=scale(raw,10000-std::min(10000,magnitude(s,EffectKind::guard,last_tick_)));
            // A direct attack can spend a prepared dodge once. Impacts are
            // sorted by stable source/target/skill/serial before this pass,
            // so simultaneous strikes consume it reproducibly. DoT never
            // spends it and a failed/range-rejected cast never gets here.
            if(raw>0&&i.from_cast){
                auto dodge=std::find_if(s.effects.begin(),s.effects.end(),[&](const auto&e){
                    return e.kind==EffectKind::guard_once&&e.end_tick>last_tick_;
                });
                if(dodge!=s.effects.end()){
                    const int reduced=scale(raw,10000-std::min(10000,dodge->bp));
                    emit(EventKind::status,dodge->source,i.target,dodge->ability,0,raw-reduced,
                         RejectReason::none,EffectKind::guard_once);
                    raw=reduced;s.effects.erase(dodge);
                }
            }
            for(auto&e:s.effects)if(e.kind==EffectKind::shield&&e.end_tick>last_tick_&&raw){
                int use=std::min(raw,e.amount);raw-=use;e.amount-=use;
            }
            i.raw_damage=raw;
        }
        if(i.heal_bp>0)i.raw_heal=scale(i.base_damage,i.heal_bp);
        auto&sum=totals[i.target];sum.damage+=i.raw_damage;sum.heal+=i.raw_heal;
    }
    // Batch HP semantics: effects are legal against actors alive at collection;
    // damage and healing at one tick net together, not arbitrary actor priority.
    // Allocate effective amounts in sorted order, then commit final HP once.
    for(auto&[ref,sum]:totals){
        auto*t=f.find(ref);int64_t hp=*t->hp;
        sum.left_heal=std::min(sum.heal,int64_t(t->max_hp)-hp+sum.damage);
        sum.left_damage=std::min(sum.damage,hp+sum.left_heal);
        *t->hp=int(hp+sum.left_heal-sum.left_damage);
    }
    for(auto&i:impacts){
        auto it=totals.find(i.target);if(it==totals.end())continue;
        auto&sum=it->second;
        if(i.damage_bp>0){
            int actual=int(std::min<int64_t>(i.raw_damage,sum.left_damage));sum.left_damage-=actual;
            emit(EventKind::hit,i.source,i.target,i.skill,i.serial,actual);
            if(actual){
                sum.killer=i.source;sum.kill_skill=i.skill;sum.kill_serial=i.serial;
                states_[i.source].in_combat_until=last_tick_+50;
                states_[i.target].in_combat_until=last_tick_+50;
            }
        }
        if(i.heal_bp>0){
            int actual=int(std::min<int64_t>(i.raw_heal,sum.left_heal));sum.left_heal-=actual;
            emit(EventKind::heal,i.source,i.target,i.skill,i.serial,actual);
        }
    }
    for(auto&i:impacts){
        apply_effect(i.effect,i.duration,i.bp,i,f,rules);
        apply_effect(i.second,i.second_duration,i.second_bp,i,f,rules);
        if(i.interrupt_accepted)emit(EventKind::status,i.source,i.target,i.skill,i.serial,0,RejectReason::none,EffectKind::interrupt);
    }
    std::set<Ref> died;
    for(auto&[ref,sum]:totals){
        auto*t=f.find(ref);auto&s=states_[ref];
        if(*t->hp>0||s.dead)continue;
        s.dead=true;s.cast={};s.auto_target={};s.selected={};s.effects.clear();
        died.insert(ref);
        emit(EventKind::death,sum.killer,ref,sum.kill_skill,sum.kill_serial);
    }
    if(!died.empty())for(auto&[ref,s]:states_){
        if(died.count(s.selected))s.selected={};
        if(died.count(s.auto_target))s.auto_target={};
        if(s.cast.active&&died.count(s.cast.target)){
            emit(EventKind::cast_cancel,ref,s.cast.target,s.cast.ability,s.cast.serial,0,RejectReason::dead);s.cast={};
        }
    }
}
}
