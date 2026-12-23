#pragma once
#include "../core/terrain.hpp"
namespace mmo {
enum class GrowthZone { starter,forest,desert,north,volcanic,cursed,frontier,sea };
struct ZoneRule {const char* name;int low,high;};
inline constexpr ZoneRule rule(GrowthZone id){
    constexpr ZoneRule defs[]={{"Стартовые земли",1,10},{"Древние леса",10,25},
        {"Пустыня",25,40},{"Север",40,60},{"Вулканические земли",60,80},
        {"Проклятые земли",80,100},{"Пограничье",0,0},{"Море",0,0}};
    return defs[int(id)];
}
inline bool zone_oval(int mx,int my,int x,int y,int rx,int ry){
    long long dx=mx-x,dy=my-y;
    return dx*dx*ry*ry+dy*dy*rx*rx<=1LL*rx*rx*ry*ry;
}
// Macro coordinates only. These ranges and art hints do NOT enable PvP or loot.
inline GrowthZone growth_zone(Region b,int x,int y){
    switch(b){
    case Region::green:return zone_oval(x,y,83,115,31,17)||zone_oval(x,y,91,66,21,10)?GrowthZone::forest:GrowthZone::starter;
    case Region::desert:return GrowthZone::desert;
    case Region::frost:return GrowthZone::north;
    case Region::volcanic:return GrowthZone::volcanic;
    case Region::frontier:return zone_oval(x,y,216,97,16,12)?GrowthZone::cursed:GrowthZone::frontier;
    default:return GrowthZone::sea;
    }
}
inline bool disputed(Region b,int x,int y){
    return b!=Region::sea&&(zone_oval(x,y,145,96,10,7)||zone_oval(x,y,181,96,10,8));
}
}
