#include "world_adapter.hpp"
#include "../core/world.hpp"
#include <algorithm>
#include <cmath>

namespace mmo::arena {
namespace {
Vec position(Position p){return {p.x_centi/100.,p.y_centi/100.};}
Vec safe_return(const World&w,Vec p){
    if(w.combat_clear(0,p))return p;
    // A changed layout never silently sends a participant into a wall.
    const int x=int(std::floor(p.x)),y=int(std::floor(p.y));
    for(int r=0;r<=8;++r)for(int dy=-r;dy<=r;++dy)for(int dx=-r;dx<=r;++dx){
        if(std::max(std::abs(dx),std::abs(dy))!=r)continue;
        Vec q{x+dx+.5,y+dy+.5};if(w.combat_clear(0,q))return q;
    }
    return {-1,-1};
}
}
const Interior* WorldAdapter::room(const World&w){
    const auto& rooms=w.terrain().interiors();
    auto r=std::find_if(rooms.begin(),rooms.end(),[](auto&v){return v.id==3&&v.type==Facility::arena_registry;});
    return r==rooms.end()?nullptr:&*r;
}
Vec WorldAdapter::desk(const Interior&r){return {r.stop_x+.5,r.stop_y+.5};}
const Actor* WorldAdapter::find(const World&w,SourceId key){
    if(w.people().empty())return nullptr;
    if(key==w.owner(w.people().front()))return &w.people().front();
    if(key<2||key>w.people().size())return nullptr;
    const auto&a=w.people()[size_t(key-1)];
    return a.id==key?&a:nullptr;
}
Actor* WorldAdapter::find(World&w,SourceId key){
    return const_cast<Actor*>(find(static_cast<const World&>(w),key));
}
bool WorldAdapter::available(const World&w,const Actor&a){
    const auto r=w.combat_ref(a);
    const auto state=w.fight_view(r);
    return a.hp>0&&a.level>=1&&a.level<=100&&int(a.job)>=0&&int(a.job)<=3&&
        w.combat_space(a)==0&&!state.dead&&!state.cast.active&&!state.auto_target&&
        state.in_combat_until<=w.tick_count()&&!a.work_station&&
        !w.ledger().account(a.id).rest_station;
}
bool WorldAdapter::eligible(const World&w,const Actor&a,bool require_desk){
    auto*r=room(w);
    return r&&available(w,a)&&r->contains(a.pos.x,a.pos.y)&&w.combat_clear(0,a.pos)&&
           (!require_desk||distance(a.pos,desk(*r))<=1.6);
}
Participant WorldAdapter::snapshot(const World&w,const Actor&a){
    return {w.owner(a),w.combat_ref(a),a.level,
        {int32_t(std::lround(a.pos.x*100)),int32_t(std::lround(a.pos.y*100))},
        a.hp,a.energy};
}
bool WorldAdapter::owns_space(InstanceId s,combat::Ref r)const{
    const auto i=queue_.matches().find(s);
    if(!s||i==queue_.matches().end())return false;
    const auto&m=i->second;
    return (!m.a_returned&&m.a.ref==r)||(!m.b_returned&&m.b.ref==r);
}
WorldStatus WorldAdapter::status(const World&w,const Actor&a)const{
    const auto key=w.owner(a);WorldStatus out;
    auto*r=room(w);
    out.near_registration=r&&w.combat_space(a)==0&&r->contains(a.pos.x,a.pos.y)&&distance(a.pos,desk(*r))<=1.6;
    out.ladder=queue_.rating(key);
    if(auto t=queue_.queued(key)){
        out.in_queue=true;out.waited_ticks=w.tick_count()>=t->joined_tick?w.tick_count()-t->joined_tick:0;
    }
    if(auto m=queue_.match_for(key)){
        out.in_match=m->phase!=Phase::returning;out.pending_return=m->phase==Phase::returning;
        out.instance=m->instance;out.phase=m->phase;out.result=m->result;
        out.report=arena::report(*m,w.tick_count());
        const auto&other=m->a.source==key?m->b:m->a;
        out.opponent=other.source;out.opponent_ref=other.ref;out.opponent_level=other.level;
    }else if(auto it=recent_.find(key);it!=recent_.end()){
        out.result=it->second;
        if(auto r=recent_reports_.find(key);r!=recent_reports_.end())out.report=r->second;
    }
    out.can_register=!out.in_queue&&!out.in_match&&!out.pending_return&&eligible(w,a,true);
    return out;
}
EnqueueCode WorldAdapter::enqueue(World&w,Actor&a,bool consent){
    if(!consent||!eligible(w,a,true)||find(w,w.owner(a))!=&a)return EnqueueCode::invalid;
    auto result=queue_.enqueue(snapshot(w,a),w.tick_count());
    if(result==EnqueueCode::queued){recent_.erase(w.owner(a));recent_reports_.erase(w.owner(a));}
    return result;
}
bool WorldAdapter::cancel(World&w,Actor&a){
    const auto key=w.owner(a);
    if(!queue_.cancel(key,w.tick_count()))return false;
    bookings_.erase(key);next_attempt_[key]=w.tick_count()+600;
    return true;
}
bool WorldAdapter::leave_profile(World&w){
    if(w.people().empty())return false;
    auto&a=w.player();const auto key=w.owner(a);
    queue_.cancel(key,w.tick_count());
    if(auto m=queue_.match_for(key);m&&m->phase!=Phase::returning)
        queue_.abort(m->instance,w.tick_count(),FinishReason::cancelled);
    returns_now(w);
    return w.combat_space(a)==0&&!queue_.match_for(key);
}
void WorldAdapter::returns_now(World&w){
    for(const auto& order:queue_.pending_returns()){
        auto*a=find(w,order.member.source);if(!a)continue;
        const auto space=w.combat_space(*a);
        if(space!=0){
            if(space!=order.instance||w.combat_ref(*a)!=order.member.ref)continue;
            const auto p=safe_return(w,position(order.member.return_pos));
            if(!w.combat_clear(0,p)||!w.transfer_combat(*a,0,p,true))continue;
            const auto cap=stats(*a);
            a->hp=std::clamp(order.member.return_hp,1,cap.hp);
            a->energy=std::clamp(order.member.return_energy,0,cap.energy);
            a->swift_until=std::min(a->swift_until,w.tick_count());
        }else if(w.combat_ref(*a)!=order.member.ref){
            // A new life/profile in overworld must never be moved by an old duel.
            continue;
        }
        // Already in overworld means transfer never happened (or was restored
        // as a returned live actor). Do not re-heal or teleport it.
        const auto match=queue_.matches().find(order.instance);
        auto report=match==queue_.matches().end()?std::nullopt:arena::report(match->second,w.tick_count());
        if(queue_.ack_return(order.instance,order.member.source)){
            recent_[order.member.source]=order.result;
            if(report)recent_reports_[order.member.source]=*report;
            else recent_reports_.erase(order.member.source);
            bookings_.erase(order.member.source);next_attempt_[order.member.source]=w.tick_count()+600;
        }
    }
}
void WorldAdapter::transfer(World&w,const Match&m){
    auto*a=find(w,m.a.source),*b=find(w,m.b.source);
    bool ok=a&&b&&w.combat_ref(*a)==m.a.ref&&w.combat_ref(*b)==m.b.ref&&
        eligible(w,*a,false)&&eligible(w,*b,false)&&
        w.transfer_combat(*a,m.instance,spawn(false),true)&&
        w.transfer_combat(*b,m.instance,spawn(true),true)&&
        queue_.confirm_start(m.instance,w.tick_count());
    if(!ok)queue_.abort(m.instance,w.tick_count(),FinishReason::transfer_failed);
}
void WorldAdapter::prepare(World&w){
    returns_now(w);
    for(const auto&[id,m]:queue_.matches()){
        if(m.phase!=Phase::active)continue;
        const Actor*a=find(w,m.a.source),*b=find(w,m.b.source);
        if(!a||!b||w.combat_space(*a)!=id||w.combat_space(*b)!=id||
            w.combat_ref(*a)!=m.a.ref||w.combat_ref(*b)!=m.b.ref)
            queue_.abort(id,w.tick_count(),FinishReason::transfer_failed);
    }
    returns_now(w);
}
void WorldAdapter::after_battle(World&w){
    const auto now=w.tick_count();
    for(const auto&[id,m]:queue_.matches()){
        if(m.phase!=Phase::active)continue;
        const Actor*a=find(w,m.a.source),*b=find(w,m.b.source);
        if(!a||!b||w.combat_space(*a)!=id||w.combat_space(*b)!=id||
            w.combat_ref(*a)!=m.a.ref||w.combat_ref(*b)!=m.b.ref)continue;
        queue_.resolve(id,now,w.fight_events());
    }
    const Lookup live=[&](SourceId key)->std::optional<Participant>{
        auto*a=find(w,key);
        return a&&eligible(w,*a,false)?std::optional<Participant>(snapshot(w,*a)):std::nullopt;
    };
    auto started=queue_.tick(now,live,now%10==0?4:0);
    for(const auto&m:started)transfer(w,m);
    returns_now(w);
}
}
