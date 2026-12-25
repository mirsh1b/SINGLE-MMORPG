#include "ai_internal.hpp"
#include <array>
namespace mmo::combat::ai::detail {
namespace {
constexpr double tau=6.283185307179586;
Point around(Point p,double angle,int radius){
    return {int32_t(std::lround(p.x+std::cos(angle)*radius)),
            int32_t(std::lround(p.y+std::sin(angle)*radius))};
}
bool clear_and_path(const Unit&u,const Context&c,Point p){
    auto s=u.fighter.space;
    if(!c.ground.clear(s,p)||(u.fighter.ref.kind==Kind::creature&&c.ground.protected_zone(s,p)))return false;
    return c.ground.reachable(s,position(u.fighter),p);
}
bool los_at(const Unit&u,const Unit&t,const Context&c,Point p){
    FighterView v=u.fighter;v.x_centi=p.x;v.y_centi=p.y;
    return c.rules.los(v,t.fighter);
}
}
bool attack_position(const Unit&u,const Unit&t,const Context&c,int preferred,Point&answer){
    Point source=position(u.fighter),target=position(t.fighter);
    preferred=std::max(40,preferred);
    const double toward=std::atan2(double(source.y)-target.y,double(source.x)-target.x);
    auto legal_ring=[&](Point q){
        // Keep pursuit within the actual den. An NPC trying to farm should
        // position inside the target's leash, not deliberately kite every
        // mob out until its return immunities could be exploited.
        if(u.fighter.ref.kind==Kind::creature&&u.species>=0&&u.species<=7){
            const auto& m=profile(u.species);
            return distance(q,u.den_center)<=std::min(m.leash_cap,u.roam+m.leash_bonus);
        }
        if(u.fighter.ref.kind==Kind::npc&&t.fighter.ref.kind==Kind::creature&&t.species>=0&&t.species<=7){
            const auto& m=profile(t.species);
            return distance(q,t.den_center)<=std::max(100,std::min(m.leash_cap,t.roam+m.leash_bonus)-55);
        }
        return true;
    };
    struct Candidate{Point p;double score;};
    std::vector<Candidate> candidates;
    for(int ring=0;ring<2;ring++)for(int dir=0;dir<12;dir++){
        const int radius=ring?std::max(40,preferred*2/3):preferred;
        Point q=around(target,toward+dir*tau/12.,radius);
        if(!legal_ring(q)||!c.ground.clear(u.fighter.space,q)||!los_at(u,t,c,q))continue;
        if(u.fighter.ref.kind==Kind::creature&&c.ground.protected_zone(u.fighter.space,q))continue;
        candidates.push_back({q,distance(source,q)+ring*35.});
    }
    std::sort(candidates.begin(),candidates.end(),[](auto&a,auto&b){
        return a.score==b.score?std::tie(a.p.x,a.p.y)<std::tie(b.p.x,b.p.y):a.score<b.score;});
    for(size_t i=0;i<std::min<size_t>(8,candidates.size());i++)
        if(clear_and_path(u,c,candidates[i].p)){answer=candidates[i].p;return true;}
    // For long-distance travel (NPC farming), route to the actual legal unit
    // position rather than inventing a camp coordinate. Stop short via next tick.
    if(distance(source,target)>preferred*3&&legal_ring(target)&&clear_and_path(u,c,target)){answer=target;return true;}
    return false;
}
bool dodge(const Unit&u,const Context&c,Point&answer,int delay){
    if(has_effect(u.state,EffectKind::root,c.tick)||has_effect(u.state,EffectKind::stun,c.tick))return false;
    const bool resident=u.fighter.ref.kind==Kind::npc;
    Point source=position(u.fighter);
    struct Danger{Point center;int radius=0;uint64_t finish=0;Ref caster{};};
    std::vector<Danger> danger;
    for(auto* caster:c.senses.nearby_casts(u.fighter.space,source,1000)){
        if(!hostile(u,*caster,c))continue;
        auto& pending=caster->state.cast;
        if(!pending.active||!pending.ability||pending.finish_tick<c.tick||(!resident&&pending.finish_tick==c.tick)||pending.finish_tick>c.tick+12)continue;
        auto* ability=c.rules.ability(pending.ability);if(!ability||ability->damage_bp<=0)continue;
        // A visible telegraph must have been active for the observer's reaction time.
        if(delay>0&&pending.finish_tick-c.tick+delay>ability->cast_ticks)continue;
        auto* recipient=c.senses.find(pending.target);
        Point center=position(caster->fighter);int radius=0;
        bool own_area=ability->target==TargetMode::enemy_area&&ability->range_centi==0;
        if(own_area)radius=ability->radius_centi;
        else if(pending.target==u.fighter.ref){
            // P0 dynamic-target casts are avoided by exceeding real cast
            // reach or breaking LOS, not pretending their center is fixed.
            radius=ability->range_centi;
        }else if(ability->target==TargetMode::enemy_area&&recipient){
            center=position(recipient->fighter);radius=ability->radius_centi;
        }
        // Movement precedes resolution, including on the impact tick. Stay
        // clear until impact instead of stepping back into range a tick early.
        const double gap=distance(source,center)-radius;
        const double step=std::max(1,u.speed)/10.;
        if(resident){
            const auto ticks=pending.finish_tick-c.tick+1;
            if(gap+ticks*step<=0)continue; // can't outrun it, keep attacking
            if(u.state.cast.active&&u.state.cast.finish_tick<=pending.finish_tick&&
               (u.state.cast.finish_tick<=c.tick||gap+(pending.finish_tick-u.state.cast.finish_tick)*step>0))continue;
        }
        if(radius>0&&gap<=(resident?step+15:15)&&visible(*caster,u,c))
            danger.push_back({center,radius,pending.finish_tick,caster->fighter.ref});
    }
    if(danger.empty())return false;
    std::sort(danger.begin(),danger.end(),[](auto&a,auto&b){return std::tie(a.finish,a.caster)<std::tie(b.finish,b.caster);});
    int possible=std::max(15,int((danger[0].finish-c.tick+(resident?1:0))*uint64_t(std::max(50,u.speed))/10));
    struct Candidate {Point p;double score;};std::vector<Candidate> options;
    auto margin=[&](Point p){double m=1e9;for(auto&d:danger)m=std::min(m,distance(p,d.center)-d.radius);return m;};
    const double initial=margin(source);
    // Real movement budget; best reachable point may improve risk but not
    // guarantee a dodge if the actor waited too long.
    for(int step=1;step<=2;step++)for(int dir=0;dir<16;dir++){
        Point q=around(source,dir*tau/16.,possible*step/2);
        if(!c.ground.clear(u.fighter.space,q))continue;
        double m=margin(q);
        if(m<=initial+8)continue;
        options.push_back({q,m});
    }
    std::sort(options.begin(),options.end(),[](auto&a,auto&b){
        return a.score==b.score?std::tie(a.p.x,a.p.y)<std::tie(b.p.x,b.p.y):a.score>b.score;});
    for(size_t i=0;i<std::min<size_t>(8,options.size());i++)
        if(clear_and_path(u,c,options[i].p)){answer=options[i].p;return true;}
    return false;
}
}
