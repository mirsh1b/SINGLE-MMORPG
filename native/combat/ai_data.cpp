#include "ai.hpp"
#include <algorithm>
#include <cmath>

namespace mmo::combat::ai {
namespace {
constexpr MobProfile data[]={
    // key, aggro, assist, leash bonus/cap, speed, hostile/elite/ranged/dodge,
    // HP bp, armor intent bp, auto damage bp, reach, windup/period, respawn, skills.
    {"west.grey_wolf",350,400,600,1200,400,true,false,false,false,8200,400,9000,125,4,16,18,1001,0},
    {"west.wild_boar",0,0,500,1200,300,false,false,false,false,12200,1300,11000,140,5,20,23,1017,0},
    {"west.forest_outlaw",500,400,700,1400,330,true,false,true,true,10000,1000,9500,460,7,21,40,1033,0},
    {"west.frost_troll",400,0,700,1400,240,true,false,false,false,16000,1800,11500,160,7,24,75,1049,1050},
    {"dune_scorpion",340,0,600,1200,350,true,false,false,false,9500,800,8200,130,5,18,48,1065,0},
    {"caravan_raider",520,450,800,1400,350,true,false,true,true,10400,1100,9500,520,7,23,52,1081,0},
    {"basalt_sentinel",450,0,800,1400,250,true,true,false,false,20800,2600,11000,170,7,24,125,1097,1098},
    {"cursed_revenant",500,350,900,1600,320,true,false,false,true,16200,2200,11000,170,6,20,108,1113,1114}
};
AbilityDef ability(SkillId id,TargetMode mode,int range,int radius,int count,int cast,int cd,int dmg,
                   EffectKind effect=EffectKind::none,int duration=0,int bp=0){
    AbilityDef a;a.id=id;a.job=255;a.target=mode;a.range_centi=range;a.radius_centi=radius;
    a.max_targets=uint8_t(count);a.cast_ticks=uint16_t(cast);a.cooldown_ticks=uint16_t(cd);
    a.gcd_ticks=8;a.damage_bp=dmg;a.effect=effect;a.effect_ticks=uint16_t(duration);a.effect_bp=bp;
    a.moving_cast=false;a.interruptible=true;return a;
}
}
const MobProfile& profile(int kind){return data[std::clamp(kind,0,7)];}
int monster_hp(int kind,int level){
    int l=std::clamp(level,1,100);return (75+12*l)*profile(kind).hp_bp/10000;
}
int monster_damage(int level){return int(std::lround(6+.65*std::clamp(level,1,100)));}
int monster_armor(int kind,int level){
    // Battle currently subtracts real flat armor, not a percent. Approximate
    // the proposed fractional protection against average class damage at L.
    return int(std::lround((16+2.35*std::clamp(level,1,100))*profile(kind).armor_bp/10000.));
}
const std::vector<AbilityDef>& monster_abilities(){
    static const std::vector<AbilityDef> a={
        ability(1001,TargetMode::enemy,350,0,1,7,60,12500,EffectKind::dot,30,1600),
        // Targeted charge P0: dodge by breaking range/LOS; no fixed line or
        // physical knockback until the shared resolver supports it.
        ability(1017,TargetMode::enemy,500,0,1,10,80,15000,EffectKind::slow,20,2000),
        ability(1033,TargetMode::enemy,170,0,1,6,70,8000,EffectKind::slow,20,2500),
        ability(1049,TargetMode::enemy_area,0,260,8,13,90,17500,EffectKind::slow,30,3000),
        []{
            auto a=ability(1050,TargetMode::enemy_area,600,150,6,12,120,12500);
            a.spatial_shape=spatial::Shape::circle;return a;
        }(),
        ability(1065,TargetMode::enemy,160,0,1,8,70,11000,EffectKind::dot,40,2000),
        ability(1081,TargetMode::enemy,550,0,1,12,80,16000),
        ability(1097,TargetMode::enemy_area,0,280,8,15,100,18000,EffectKind::dot,30,1200),
        ability(1098,TargetMode::self,0,0,1,10,150,0,EffectKind::guard,25,4000),
        // P0 AoE circles use real cast center; directional cone and reduced
        // healing remain planned and are not represented as a fake debuff.
        ability(1113,TargetMode::enemy_area,0,240,6,11,90,13500),
        ability(1114,TargetMode::enemy_area,0,280,8,10,80,15000),
    };
    return a;
}
const AbilityDef* monster_ability(SkillId id){
    for(auto&a:monster_abilities())if(a.id==id)return &a;
    return nullptr;
}
}
