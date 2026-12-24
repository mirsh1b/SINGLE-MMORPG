#include "rules.hpp"
#include "../combat/respawn_policy.hpp"
#include <algorithm>
#include <set>
namespace mmo::encounter {
unsigned Encounter::camp_respawn_delay(const World&w,int den_id,unsigned base,combat::Ref killing_actor)const{
    using namespace combat;using namespace combat::ai;
    if(base==0||den_id<0||size_t(den_id)>=w.wildlife().dens().size())return base;
    auto&den=w.wildlife().dens()[den_id];
    Point center=centi({den.x+.5,den.y+.5});
    int radius=std::clamp(den.leash+8,12,32)*100;
    std::set<Ref> den_units;
    for(const auto&c:w.wildlife().living())if(c.den==den_id){
        auto*l=life(Kind::creature,c.id);if(l)den_units.emplace(Ref{Kind::creature,c.id,l->generation});
    }
    auto target_in_den=[&](Ref target){return den_units.count(target)!=0;};
    std::set<Ref> recent_engagement;
    for(auto&e:battle_.events())if(target_in_den(e.target)&&
        ((e.kind==EventKind::hit&&e.amount>0)||e.kind==EventKind::cast_start))
        recent_engagement.insert(e.source);
    std::vector<GrinderSample> candidates;
    for(auto&a:w.people()){
        if(a.hp<=0||space(w,a)||a.level<std::max(1,den.low-4)||a.level>std::min(100,den.high+7))continue;
        Point pos=centi(a.pos);if(ai::distance(pos,center)>radius)continue;
        auto ref=actor_ref(w,a);auto state=battle_.view(ref);
        bool engaging=ref==killing_actor||recent_engagement.count(ref)||target_in_den(state.auto_target)||
                      (state.cast.active&&target_in_den(state.cast.target));
        auto b=brains_.find(ref);
        if(!engaging&&b!=brains_.end()&&target_in_den(b->second.target)){
            const auto phase=b->second.phase;
            engaging=phase==Phase::chase||phase==Phase::fight||phase==Phase::alert;
        }
        // Selection alone, proximity alone, resting/market/AFK, arena or
        // dead characters cannot accelerate a camp's timer.
        if(engaging)candidates.push_back({ref,0,pos,a.level,true,true,den_id});
    }
    return adaptive_respawn_ticks(base,active_grinders(candidates,den_id,center,radius,den.low,den.high));
}
}
