#pragma once
#include <cstdint>

namespace mmo::combat::spatial {
// Independent storage types: types.hpp can include this header without
// a cyclic dependency on the combat geometry functions that use FighterView.
struct Point {
    int32_t x=0,y=0;
    friend bool operator==(Point a,Point b){return a.x==b.x&&a.y==b.y;}
    friend bool operator!=(Point a,Point b){return !(a==b);}
};
enum class Shape:uint8_t {none,circle,cone,corridor};
// Optional frozen geometry for Pending and the versioned checkpoint.
// The existing Pending already carries the source state key/finish tick,
// while TargetMode belongs to the validated skill definition.
struct FixedAim {
    Shape shape=Shape::none;
    int32_t range_centi=0,radius_centi=0,slope_bp=0;
    uint8_t max_targets=0;
    uint32_t space=0;
    Point origin{},aim{};
    uint64_t start_tick=0;
    explicit operator bool()const{return shape!=Shape::none;}
    bool empty()const{
        return shape==Shape::none&&range_centi==0&&radius_centi==0&&
               slope_bp==0&&max_targets==0&&space==0&&origin==Point{}&&
               aim==Point{}&&start_tick==0;
    }
};
}
