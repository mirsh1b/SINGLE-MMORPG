#include "battle_internal.hpp"

namespace mmo::combat {
using namespace detail;
void Battle::emit(EventKind kind,Ref source,Ref target,SkillId ability,uint64_t serial,int amount,RejectReason reason,EffectKind effect){
    events_.push_back({next_event_++,last_tick_,serial,kind,source,target,ability,amount,reason,effect});
}
SubmitCode Battle::submit(const Request&r){
    if(!valid_ref(r.source)||r.serial==0||int(r.kind)>int(CommandKind::Cancel)||
       ((r.target.id||r.target.life)&&!valid_ref(r.target)))return SubmitCode::invalid;
    auto it=states_.find(r.source);
    uint64_t highest=it==states_.end()?0:it->second.last_serial;
    if(r.serial==highest&&highest)return SubmitCode::replay;
    if(r.serial<highest)return SubmitCode::stale;
    auto pending=queue_.find(r.source);
    size_t count=0;
    if(pending!=queue_.end())for(auto&q:pending->second){
        if(q.serial==r.serial)return SubmitCode::replay;
        highest=std::max(highest,q.serial);++count;
    }
    if(r.serial<highest)return SubmitCode::stale;
    if(count>=8||queued_>=16384)return SubmitCode::queue_full;
    queue_[r.source].push_back(r);++queued_;return SubmitCode::queued;
}
Snapshot Battle::view(Ref r)const{auto it=states_.find(r);return it==states_.end()?Snapshot{}:it->second;}
int Battle::move_bp(Ref ref)const{return move_bp(ref,last_tick_);}
int Battle::move_bp(Ref ref,uint64_t tick)const{
    auto it=states_.find(ref);
    if(it==states_.end())return 10000;
    auto&s=it->second;
    if(s.dead||status(s,EffectKind::stun,tick)||status(s,EffectKind::root,tick))return 0;
    return std::max(0,10000-std::min(10000,magnitude(s,EffectKind::slow,tick)));
}
void Battle::cancel_actions(Ref ref,bool clear_target){
    auto it=states_.find(ref);
    if(it!=states_.end()){
        it->second.cast={};it->second.auto_target={};
        if(clear_target)it->second.selected={};
    }
    auto pending=queue_.find(ref);
    if(pending!=queue_.end()){
        if(it!=states_.end())for(const auto&r:pending->second)it->second.last_serial=std::max(it->second.last_serial,r.serial);
        queued_-=pending->second.size();queue_.erase(pending);
    }
}
void Battle::clear_transient(Ref ref){
    cancel_actions(ref);
    auto it=states_.find(ref);
    if(it!=states_.end()){
        auto serial=it->second.last_serial;bool dead=it->second.dead;
        it->second=Snapshot{};it->second.last_serial=serial;it->second.dead=dead;
    }
}
void Battle::retire(Ref ref){
    cancel_actions(ref);states_.erase(ref);
    for(auto&[other,s]:states_){
        if(s.selected==ref)s.selected={};
        if(s.auto_target==ref)s.auto_target={};
        if(s.cast.target==ref)s.cast={};
        // An existing DoT source from an extinct life must not effect a new life.
        s.effects.erase(std::remove_if(s.effects.begin(),s.effects.end(),[&](auto&e){return e.kind==EffectKind::dot&&e.source==ref;}),s.effects.end());
    }
}
void Battle::process_request(const Request&r,Frame&f,const Rules&rules){
    auto* a=f.find(r.source);
    auto reject=[&](RejectReason code){emit(EventKind::rejected,r.source,r.target,r.ability,r.serial,0,code);};
    if(!a){reject(RejectReason::invalid_target);return;}
    auto&s=states_[r.source];
    if(r.serial<=s.last_serial){reject(RejectReason::stale);return;}
    s.last_serial=r.serial;
    if(*a->hp<=0||s.dead){reject(RejectReason::dead);return;}
    switch(r.kind){
    case CommandKind::Select:{
        auto*t=f.find(r.target);
        if(!t||*t->hp<=0){reject(RejectReason::invalid_target);return;}
        if(a->space!=t->space){reject(RejectReason::wrong_space);return;}
        if(!within(*a,*t,2400)){reject(RejectReason::out_of_range);return;}
        if(a->ref!=t->ref&&!rules.los(*a,*t)){reject(RejectReason::no_los);return;}
        if(s.selected!=r.target){s.auto_target={};if(s.cast.automatic)s.cast={};}
        s.selected=r.target;emit(EventKind::selected,r.source,r.target,0,r.serial);return;
    }
    case CommandKind::Clear:
        s.selected={};s.auto_target={};if(s.cast.automatic)s.cast={};
        emit(EventKind::selected,r.source,{},0,r.serial);return;
    case CommandKind::AutoOff:
        s.auto_target={};if(s.cast.automatic)s.cast={};
        emit(EventKind::auto_changed,r.source,{},0,r.serial);return;
    case CommandKind::Cancel:
        if(s.cast.active){emit(EventKind::cast_cancel,r.source,s.cast.target,s.cast.ability,s.cast.serial);s.cast={};}
        return;
    case CommandKind::AutoOn:{
        Ref target=r.target?r.target:s.selected;auto*t=f.find(target);
        auto reason=check_target(*a,t,rules,false,0,false);
        // Legal target may be out of range; the world adapter can request
        // normal pathing to it. LOS must still permit initial selection.
        if(reason!=RejectReason::none){reject(reason);return;}
        s.auto_target=target;emit(EventKind::auto_changed,r.source,target,0,r.serial);return;
    }
    case CommandKind::Cast:break;
    }
    auto* def=rules.ability(r.ability);
    if(!def||def->id!=r.ability||!valid_ability(*def)){reject(RejectReason::unknown_ability);return;}
    auto& d=*def;
    if(d.job!=a->job){reject(RejectReason::wrong_class);return;}
    if(a->level<d.level){reject(RejectReason::level);return;}
    if(!rules.learned(*a,d)){reject(RejectReason::unknown_ability);return;}
    if(!rules.equipment(*a,d)){reject(RejectReason::bad_equipment);return;}
    if(status(s,EffectKind::stun,last_tick_)){reject(RejectReason::stunned);return;}
    if(status(s,EffectKind::silence,last_tick_)){reject(RejectReason::silenced);return;}
    if(status(s,EffectKind::disarm,last_tick_)&&(a->job<=1||a->job==3)&&d.damage_bp){reject(RejectReason::disarmed);return;}
    if(s.cast.active){reject(RejectReason::busy);return;}
    if(last_tick_<s.gcd_ready||last_tick_<ready(s,d.id)){reject(RejectReason::cooldown);return;}
    if(a->moving&&!d.moving_cast&&d.cast_ticks>0){reject(RejectReason::moving);return;}
    Ref target=r.target?r.target:s.selected;
    if(d.target==TargetMode::self||d.target==TargetMode::party_area||(d.target==TargetMode::enemy_area&&d.range_centi==0))target=r.source;
    if(d.target==TargetMode::friendly&&!target)target=r.source;
    const bool own_area=d.target==TargetMode::enemy_area&&d.range_centi==0;
    auto*t=f.find(target);
    auto reason=own_area?RejectReason::none:check_target(*a,t,rules,friendly(d.target),d.range_centi);
    if(reason!=RejectReason::none){reject(reason);return;}
    spatial::FixedAim fixed_aim;
    if(d.spatial_shape!=spatial::Shape::none){
        if(!t){reject(RejectReason::invalid_target);return;}
        const auto locked=spatial::lock(spatial_pattern(d),*a,*t,last_tick_,last_tick_+d.cast_ticks,rules);
        if(!locked){reject(locked.reason);return;}
        fixed_aim=spatial::freeze(locked.telegraph);
    }
    int price=cost(a->max_resource,d.cost_bp);
    if((d.cost_bp&&a->max_resource==0)||*a->resource<price){reject(RejectReason::no_resource);return;}
    *a->resource-=price;
    s.gcd_ready=last_tick_+d.gcd_ticks;set_ready(s,d.id,last_tick_+d.cooldown_ticks);
    s.cast={target,d.id,r.serial,last_tick_+d.cast_ticks,a->base_damage,false,true,a->stats_revision,0,0};
    if(fixed_aim){
        // Fixed area survives departure/death of the originally aimed target;
        // source death/transfer still cancels via the same Pending lifecycle.
        s.cast.fixed_aim=fixed_aim;s.cast.target=r.source;
    }
    if(!friendly(d.target)){s.in_combat_until=last_tick_+50;if(t&&t->ref!=a->ref)states_[t->ref].in_combat_until=last_tick_+50;}
    emit(EventKind::cast_start,r.source,target,d.id,r.serial,price);
}
void Battle::start_autos(Frame&f,const Rules&rules){
    for(auto [ref,a]:f.fighters){
        auto&s=states_[ref];if(!s.auto_target||s.cast.active||s.dead||*a->hp<=0||a->moving||
           last_tick_<s.auto_ready||status(s,EffectKind::stun,last_tick_)||status(s,EffectKind::disarm,last_tick_))continue;
        auto*t=f.find(s.auto_target);
        auto reason=check_target(*a,t,rules,false,a->reach_centi);
        if(reason==RejectReason::invalid_target||reason==RejectReason::dead||reason==RejectReason::wrong_space||reason==RejectReason::forbidden){
            s.auto_target={};continue;
        }
        if(reason!=RejectReason::none)continue;
        s.auto_ready=last_tick_+a->attack_ticks;
        s.cast={s.auto_target,0,0,last_tick_+a->auto_windup,a->base_damage,true,true,a->stats_revision,a->reach_centi,a->auto_damage_bp};
        s.in_combat_until=last_tick_+50;states_[t->ref].in_combat_until=last_tick_+50;
        emit(EventKind::cast_start,ref,s.auto_target);
    }
}
bool Battle::step(uint64_t tick,std::vector<FighterView>&views,const Rules&rules){
    constexpr uint64_t ceiling=std::numeric_limits<uint64_t>::max()-1000000;
    if(tick==0||tick>ceiling||(last_tick_&&tick!=last_tick_+1))return false;
    Frame f;if(!f.init(views))return false;
    for(auto[ref,a]:f.fighters){
        auto it=states_.find(ref);if(it!=states_.end()&&it->second.dead&&*a->hp>0)return false; // new life required
    }
    events_.clear();last_tick_=tick;
    for(auto[ref,a]:f.fighters){auto&s=states_[ref];if(*a->hp==0){s.dead=true;s.cast={};s.auto_target={};s.selected={};}}
    for(auto&[ref,s]:states_){
        auto*a=f.find(ref);
        s.effects.erase(std::remove_if(s.effects.begin(),s.effects.end(),[&](auto&e){
            return e.kind==EffectKind::dot?e.end_tick<tick:e.end_tick<=tick;
        }),s.effects.end());
        // Expired cooldowns need not accumulate indefinitely.
        s.cooldowns.erase(std::remove_if(s.cooldowns.begin(),s.cooldowns.end(),[&](auto&c){return c.ready<=tick;}),s.cooldowns.end());
        if(!a){s.cast={};s.auto_target={};continue;} // inactive roster slots may keep timers
        if(!s.cast.active)continue;
        const auto*d=s.cast.automatic?nullptr:rules.ability(s.cast.ability);
        auto cause=RejectReason::none;
        if(a->stats_revision!=s.cast.stats_revision)cause=RejectReason::bad_equipment;
        else if(status(s,EffectKind::stun,tick))cause=RejectReason::stunned;
        else if(s.cast.automatic&&status(s,EffectKind::disarm,tick))cause=RejectReason::disarmed;
        else if(!s.cast.automatic&&status(s,EffectKind::silence,tick))cause=RejectReason::silenced;
        else if(!s.cast.automatic&&d&&d->damage_bp&&(a->job<=1||a->job==3)&&status(s,EffectKind::disarm,tick))cause=RejectReason::disarmed;
        else if(a->moving&&(!d||!d->moving_cast))cause=RejectReason::moving;
        else if(!s.cast.automatic&&(!d||!valid_ability(*d)))cause=RejectReason::unknown_ability;
        if(cause!=RejectReason::none){emit(EventKind::cast_cancel,ref,s.cast.target,s.cast.ability,s.cast.serial,0,cause);s.cast={};}
    }
    for(auto&[ref,commands]:queue_)for(auto&r:commands)process_request(r,f,rules);
    queue_.clear();queued_=0;
    start_autos(f,rules);
    resolve_impacts(f,rules);
    return true;
}
}
