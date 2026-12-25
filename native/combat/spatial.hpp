#pragma once
#include "types.hpp"
#include "spatial_record.hpp"

namespace mmo::combat::spatial {

// All geometry lives in native centi-tiles and fixed Battle ticks. No camera,
// sprite sizes, input device or floating point participates in hit selection.
// Native targeted combat still owns cast acceptance, costs, cooldowns and
// damage. This optional geometry describes one telegraphed area ability.
struct Pattern {
    Shape shape=Shape::circle;
    TargetMode audience=TargetMode::enemy_area;
    int32_t range_centi=0;  // circle: aim range; cone/corridor: forward reach
    int32_t radius_centi=0; // circle: radius; corridor: half-width
    int32_t slope_bp=0;    // cone only: tan(half angle)*10000 (10000 = 45°)
    uint8_t max_targets=1;
};
// A value suitable for Pending/checkpoint and for an authoritative cast_start
// event. Origin and aim never follow a moving target during the wind-up.
struct Telegraph {
    Pattern pattern{};
    Ref source{};
    uint32_t space=0;
    Point origin{},aim{};
    uint64_t start_tick=0,impact_tick=0;
};
struct Locked {
    RejectReason reason=RejectReason::invalid_command;
    Telegraph telegraph{};
    explicit operator bool()const{return reason==RejectReason::none;}
};
struct Footprint {
    Point center{};
    int32_t range_centi=0; // radius of a conservative broadphase circle
};
struct Resolution {
    RejectReason reason=RejectReason::invalid_command;
    std::vector<Ref> targets;
    explicit operator bool()const{return reason==RejectReason::none;}
};

// Explicitly narrower than the generic resolver's maximum range: a hundred
// fine tiles is ample for native abilities, bounds bucket traversal and keeps
// exact dot/cross squared products portable in int64_t (including MSVC).
inline constexpr int32_t max_extent_centi=10000;
bool valid(const Pattern&)noexcept;
bool valid(const Telegraph&)noexcept;
Point at(const FighterView&)noexcept;
FixedAim freeze(const Telegraph&)noexcept;
Telegraph expand(const FixedAim&,TargetMode,Ref source,uint64_t impact_tick)noexcept;
Locked lock(const Pattern&,const FighterView& source,const FighterView& aim,
            uint64_t start_tick,uint64_t impact_tick,const Rules&);
Footprint footprint(const Telegraph&)noexcept;
bool contains(const Telegraph&,Point)noexcept;

// Pass nearby candidates only, gathered from footprint() in the same space.
// At the impact tick, revalidate real source identity/life/position, target
// health, relation, permission and LOS at CURRENT positions. Empty targets
// with reason=none is a valid whiff, not a refunded cast or a new timer.
// Battle remains responsible for consuming Pending exactly once.
Resolution resolve(const Telegraph&,const FighterView& source,
                   const std::vector<FighterView*>& candidates,
                   uint64_t tick,const Rules&);
}
