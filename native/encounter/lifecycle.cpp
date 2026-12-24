#include "rules.hpp"
#include <algorithm>
#include <cstdlib>
#include <cstdio>
namespace mmo::encounter {
using namespace combat;
namespace {
constexpr uint64_t actor_respawn_ticks=150; // provisional P0; no inventory penalties
items::Family material_for(int kind){
    using items::Family;
    switch(kind){case 0:case 1:case 4:return Family::hide;
        case 2:case 5:return Family::fiber;case 3:case 6:case 7:return Family::ore;default:return Family::herb;}
}
}
void Encounter::respawn(World&w){
    for(auto&a:w.people_){
        auto r=actor_ref(w,a);auto&l=ensure(r.kind,r.id);
        if(a.hp>0||l.space||!l.respawn_due||w.time_<l.respawn_due)continue;
        Vec p=l.home;if(!w.combat_clear(0,p))p=local(105,96);
        // Same actor, new incarnation, no level/gear loss. Only an actual
        // due respawn event may move a dead actor to their legal home.
        if(!transfer(w,a,0,p,true))l.respawn_due=w.time_+10;
    }
    for(auto&c:w.wildlife_.members_){
        auto&l=ensure(Kind::creature,c.id);
        if(l.hp>0||l.space||!l.respawn_due||w.time_<l.respawn_due)continue;
        bool free=w.combat_clear(0,c.home);
        for(auto&other:w.wildlife_.members_)if(other.id!=c.id){
            auto* o=life(Kind::creature,other.id);
            if(o&&o->hp>0&&distance(other.pos,c.home)<.6)free=false;
        }
        for(auto&a:w.people_)if(a.hp>0&&space(w,a)==0&&distance(a.pos,c.home)<.7)free=false;
        if(!free||l.generation==UINT32_MAX){l.respawn_due=w.time_+10;continue;}
        Ref old{Kind::creature,c.id,l.generation};
        battle_.retire(old);brains_.erase(old);motion_.erase(old);
        ++l.generation;l.respawn_due=0;l.serial=0;l.hp=ai::monster_hp(c.kind,c.level);l.resource=0;
        c.pos=c.home;c.goal=c.home;c.walking=false;c.next=w.time_+8;
    }
}
void Encounter::deaths(World&w){
    auto find_actor=[&](Ref r)->Actor*{
        if(r.kind==Kind::creature)return nullptr;
        for(auto&a:w.people_)if(actor_ref(w,a)==r)return &a;
        return nullptr;
    };
    for(const auto&e:battle_.events()){
        if(e.kind!=EventKind::death)continue;
        const auto victim=e.target;
        auto&l=ensure(victim.kind,victim.id);
        if(l.generation!=victim.life)continue;
        motion_.erase(victim);
        if(victim.kind!=Kind::creature){
            auto*a=find_actor(victim);if(!a||a->hp!=0)continue;
            w.ledger_.stop_rest(*a);a->way.clear();a->cursor=0;a->velocity={};a->target=-1;
            a->work_station=0;a->visiting_room=false;a->room_seat=-1;a->leave_room_at=0;
            // Arena module owns its return/match result; never send an arena
            // defeat through normal world respawn or loot.
            if(l.space==0&&!l.respawn_due)l.respawn_due=w.time_+actor_respawn_ticks;
            if(a->id==1){pending_selection_={};w.command_={};}
            continue;
        }
        auto it=std::find_if(w.wildlife_.members_.begin(),w.wildlife_.members_.end(),[&](auto&c){return c.id==victim.id;});
        if(it==w.wildlife_.members_.end()||l.hp!=0)continue;
        auto&c=*it;c.walking=false;c.goal=c.pos;
        const auto&den=w.wildlife_.dens_[c.den];const auto&profile=ai::profile(c.kind);
        // The precombat den records had respawn=0 because death did not yet
        // exist. P0 activates the actual species respawn definition; a
        // nonzero authored den time overrides it. No immediate reappearance.
        int seconds=den.respawn_seconds>0?den.respawn_seconds:profile.respawn_seconds;
        if(seconds>0&&!l.respawn_due){
            const auto base=unsigned(std::min<int64_t>(UINT32_MAX,int64_t(seconds)*10));
            // Consume actual engagement pressure once. A later departure,
            // camera move or arrival never rewrites this committed due tick.
            l.respawn_due=w.time_+camp_respawn_delay(w,c.den,base,e.source);
        }
        auto* killer=find_actor(e.source);
        if(!killer||space(w,*killer)!=0||l.space!=0)continue;
        auto p=centi(c.pos);
        items::DeathInput d;d.key={c.id,l.generation};d.event_id=e.id;d.tick=e.tick;d.killer=w.owner(*killer);
        d.level=c.level;d.source=profile.elite?items::LootSource::elite:items::LootSource::normal;
        d.material=material_for(c.kind);d.x_centi=p.x;d.y_centi=p.y;
        auto roll=loot_.resolve(d);
        if(roll&&!roll.replay){
            // LootAuthority is the shared exactly-once kill receipt. Even
            // no-drop outcomes can credit the single actual kill.
            w.grant_xp(*killer,xp_for_defeat(killer->level,c.level));++killer->actions;
        }
    }
}
void Encounter::resolve(World&w){
    auto fighter=views(w);
    WorldRules rules(w);
    if(!battle_.step(w.time_,fighter,rules)){std::fputs("Invalid authoritative battle frame\n",stderr);std::abort();}
    deaths(w);
    for(auto&[ref,brain]:brains_)ai::observe_events(brain,ref,battle_.events(),w.time_);
    loot_.expire(w.time_);
    pending_selection_={};
}
items::ClaimResult Encounter::claim(World&w,items::DeathKey k){
    auto&a=w.people_[0];if(a.hp<=0)return {items::LootCode::invalid};
    auto p=centi(a.pos);
    return loot_.claim(w.gear_,w.owner(a),k,w.time_,p.x,p.y,space(w,a));
}
}
