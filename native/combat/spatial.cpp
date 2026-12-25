#include "spatial.hpp"
#include <algorithm>
#include <limits>
#include <utility>

namespace mmo::combat::spatial {
namespace {
constexpr int32_t position_limit=1000000; // FighterView contract
constexpr uint64_t tick_limit=std::numeric_limits<uint64_t>::max()-1000000;
bool bounded(Point p)noexcept{
    return p.x>=-position_limit&&p.x<=position_limit&&
           p.y>=-position_limit&&p.y<=position_limit;
}
bool valid_ref(Ref r)noexcept{
    return bool(r)&&int(r.kind)>=int(Kind::player)&&int(r.kind)<=int(Kind::creature);
}
bool alive(const FighterView& f)noexcept{return f.hp&&*f.hp>0;}
int64_t square(int64_t v)noexcept{return v*v;}
int64_t dist2(Point a,Point b)noexcept{
    return square(int64_t(a.x)-b.x)+square(int64_t(a.y)-b.y);
}
bool friendly(const Pattern& p)noexcept{return p.audience==TargetMode::party_area;}
bool member(const FighterView& source,const FighterView& target,bool help)noexcept{
    if(source.ref==target.ref)return help;
    return !help||(source.party&&source.party==target.party);
}
// Rules::los is the same spatial test used by native WorldRules (including
// arena walls and actual terrain). Position probes copy the source's view
// solely to supply its space and the locked point; permission is NEVER checked
// using a point probe. A Rules implementation must make LOS position-based.
FighterView probe(const FighterView& source,Point p)noexcept{
    auto view=source;view.x_centi=p.x;view.y_centi=p.y;return view;
}
RejectReason reject_at_start(const Pattern& p,const FighterView& source,
                             const FighterView& aim,const Rules& rules){
    if(!valid_ref(source.ref)||!valid_ref(aim.ref))return RejectReason::invalid_target;
    if(!alive(source)||!alive(aim))return RejectReason::dead;
    if(source.space!=aim.space)return RejectReason::wrong_space;
    if(!bounded(at(source))||!bounded(at(aim)))return RejectReason::invalid_command;
    if(source.ref==aim.ref){
        if(at(source)!=at(aim))return RejectReason::invalid_command;
        if(!friendly(p)&&(p.shape!=Shape::circle||p.range_centi!=0))return RejectReason::forbidden;
    }else if(!member(source,aim,friendly(p))||!rules.permission(source,aim,friendly(p))){
        return RejectReason::forbidden;
    }
    if(dist2(at(source),at(aim))>square(p.range_centi))return RejectReason::out_of_range;
    if(p.shape!=Shape::circle&&at(source)==at(aim))return RejectReason::invalid_command;
    if(source.ref!=aim.ref&&!rules.los(source,aim))return RejectReason::no_los;
    return RejectReason::none;
}
}
Point at(const FighterView& v)noexcept{return {v.x_centi,v.y_centi};}
bool valid(const Pattern& p)noexcept{
    if((p.audience!=TargetMode::enemy_area&&p.audience!=TargetMode::party_area)||
       p.range_centi<0||p.range_centi>max_extent_centi||
       p.radius_centi<0||p.radius_centi>max_extent_centi||
       p.max_targets<1||p.max_targets>64)return false;
    switch(p.shape){
    case Shape::none:return false;
    case Shape::circle:return p.radius_centi>0&&p.slope_bp==0;
    case Shape::cone:return p.range_centi>0&&p.radius_centi==0&&p.slope_bp>0&&p.slope_bp<=100000;
    case Shape::corridor:return p.range_centi>0&&p.radius_centi>0&&p.slope_bp==0;
    }
    return false;
}
bool valid(const Telegraph& t)noexcept{
    return valid(t.pattern)&&valid_ref(t.source)&&bounded(t.origin)&&bounded(t.aim)&&
        t.start_tick>0&&t.impact_tick>=t.start_tick&&t.impact_tick<=tick_limit&&
        t.impact_tick-t.start_tick<=std::numeric_limits<uint16_t>::max()&&
        dist2(t.origin,t.aim)<=square(t.pattern.range_centi)&&
        (t.pattern.shape==Shape::circle||t.origin!=t.aim);
}
FixedAim freeze(const Telegraph& t)noexcept{
    if(!valid(t))return {};
    const auto& p=t.pattern;
    return {p.shape,p.range_centi,p.radius_centi,p.slope_bp,p.max_targets,
            t.space,t.origin,t.aim,t.start_tick};
}
Telegraph expand(const FixedAim& fixed,TargetMode audience,Ref source,uint64_t impact)noexcept{
    return {{fixed.shape,audience,fixed.range_centi,fixed.radius_centi,fixed.slope_bp,
            fixed.max_targets},source,fixed.space,fixed.origin,fixed.aim,fixed.start_tick,impact};
}
Locked lock(const Pattern& p,const FighterView& source,const FighterView& aim,
            uint64_t start,uint64_t impact,const Rules& rules){
    if(!valid(p)||start==0||impact<start||impact>tick_limit||
       impact-start>std::numeric_limits<uint16_t>::max())return {};
    auto reason=reject_at_start(p,source,aim,rules);
    if(reason!=RejectReason::none)return {reason,{}};
    return {RejectReason::none,{p,source.ref,source.space,at(source),at(aim),start,impact}};
}
Footprint footprint(const Telegraph& t)noexcept{
    if(!valid(t))return {};
    const auto& p=t.pattern;
    if(p.shape==Shape::circle)return {t.aim,p.radius_centi};
    // A flat-ended corridor includes corner points outside its forward
    // length. range+half-width is a safe upper bound on their distance.
    return {t.origin,p.range_centi+(p.shape==Shape::corridor?p.radius_centi:0)};
}
bool contains(const Telegraph& t,Point pos)noexcept{
    if(!valid(t)||!bounded(pos))return false;
    const auto& p=t.pattern;
    if(p.shape==Shape::circle)return dist2(t.aim,pos)<=square(p.radius_centi);
    const int64_t limit=square(p.range_centi);
    const int64_t d2=dist2(t.origin,pos);
    if(d2>limit+square(p.radius_centi))return false;
    const int64_t dx=int64_t(t.aim.x)-t.origin.x,dy=int64_t(t.aim.y)-t.origin.y;
    const int64_t x=int64_t(pos.x)-t.origin.x,y=int64_t(pos.y)-t.origin.y;
    const int64_t dot=dx*x+dy*y,cross=dx*y-dy*x;
    if(dot<0)return false;
    if(p.shape==Shape::cone)
        return (cross<0?-cross:cross)*10000<=dot*p.slope_bp;
    const int64_t axis2=square(dx)+square(dy);
    return square(dot)<=limit*axis2&&square(cross)<=square(p.radius_centi)*axis2;
}
Resolution resolve(const Telegraph& t,const FighterView& source,
                   const std::vector<FighterView*>& candidates,uint64_t tick,const Rules& rules){
    if(!valid(t)||tick!=t.impact_tick)return {};
    if(t.source!=source.ref)return {RejectReason::invalid_target,{}};
    if(!alive(source))return {RejectReason::dead,{}};
    if(t.space!=source.space)return {RejectReason::wrong_space,{}};
    if(!bounded(at(source)))return {};
    const auto& p=t.pattern;
    // Directed attacks have a stationary, visible origin. A selected-target
    // circle can be cast while moving only if the existing Battle allows it;
    // the locked aim must still be in cast range and visible on impact.
    if(p.shape!=Shape::circle&&at(source)!=t.origin)return {RejectReason::moving,{}};
    if(p.shape==Shape::circle){
        if(dist2(at(source),t.aim)>square(p.range_centi))return {RejectReason::out_of_range,{}};
        if(at(source)!=t.aim&&!rules.los(source,probe(source,t.aim)))return {RejectReason::no_los,{}};
    }
    const auto pivot=footprint(t).center;
    const auto center=probe(source,pivot);
    const bool help=friendly(p);
    std::vector<std::pair<int64_t,Ref>> legal;
    for(const auto* v:candidates){
        if(!v||!valid_ref(v->ref)||!alive(*v)||v->space!=t.space||
           !contains(t,at(*v))||!member(source,*v,help))continue;
        if(v->ref!=source.ref&&(!rules.permission(source,*v,help)||!rules.los(source,*v)))continue;
        // A circle cannot leak through a wall separating its center and victim
        // even when the caster has a different direct line to that victim.
        if(p.shape==Shape::circle&&pivot!=at(*v)&&pivot!=at(source)&&!rules.los(center,*v))continue;
        legal.emplace_back(dist2(pivot,at(*v)),v->ref);
    }
    std::sort(legal.begin(),legal.end()); // stable tie by Ref, not input order
    Resolution out{RejectReason::none,{}};
    out.targets.reserve(std::min<size_t>(legal.size(),p.max_targets));
    for(auto& hit:legal){
        if(std::find(out.targets.begin(),out.targets.end(),hit.second)!=out.targets.end())continue;
        out.targets.push_back(hit.second);
        if(out.targets.size()>=p.max_targets)break;
    }
    return out;
}
}
