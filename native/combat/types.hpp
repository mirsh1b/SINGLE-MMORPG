#pragma once
#include "spatial_record.hpp"
#include <cstdint>
#include <tuple>
#include <vector>

namespace mmo::combat {
using SkillId=uint32_t;
enum class Kind:uint8_t {player=1,npc=2,creature=3};
struct Ref {
    Kind kind=Kind::player;
    uint32_t id=0,life=0;
    explicit operator bool()const{return id!=0&&life!=0;}
    friend bool operator==(Ref a,Ref b){return std::tie(a.kind,a.id,a.life)==std::tie(b.kind,b.id,b.life);}
    friend bool operator!=(Ref a,Ref b){return !(a==b);}
    friend bool operator<(Ref a,Ref b){return std::tie(a.kind,a.id,a.life)<std::tie(b.kind,b.id,b.life);}
};
struct FighterView {
    Ref ref{};
    uint32_t space=0; // 0 overworld; nonzero arena instance, never cross-space.
    int32_t x_centi=0,y_centi=0; // 100 = one native fine tile.
    uint8_t job=255; // 0 warrior, 1 ranger, 2 mage, 3 greatsword, 255 creature
    int level=1;
    int* hp=nullptr;
    int* resource=nullptr;
    int max_hp=1,max_resource=0,base_damage=1,armor=0,reach_centi=100;
    uint16_t attack_ticks=14,auto_windup=3;
    int auto_damage_bp=10000;
    uint32_t party=0;
    bool moving=false;
    uint64_t stats_revision=0;
};
enum class TargetMode:uint8_t { self,enemy,friendly,party_area,enemy_area };
enum class EffectKind:uint8_t {
    none,guard,shield,slow,root,interrupt,threat,cleanse_one,vulnerability,dot,
    stun,silence,disarm,guard_once // one direct damage impact, then consumed
};
struct AbilityDef {
    SkillId id=0;
    uint8_t job=255;
    int level=1;
    TargetMode target=TargetMode::enemy;
    int range_centi=0,radius_centi=0;
    uint8_t max_targets=1;
    uint16_t cast_ticks=0,cooldown_ticks=0,gcd_ticks=0;
    int cost_bp=0,damage_bp=0,heal_bp=0; // 10000=100%, cost rounded UP.
    EffectKind effect=EffectKind::none;
    uint16_t effect_ticks=0;
    int effect_bp=0;
    bool moving_cast=false,interruptible=true;
    EffectKind second_effect=EffectKind::none; // optional additional typed effect
    uint16_t second_ticks=0;
    int second_bp=0;
    int execute_below_bp=0,execute_damage_bp=0; // inclusive pre-impact target HP threshold and total damage multiplier.
    spatial::Shape spatial_shape=spatial::Shape::none;
    int32_t spatial_slope_bp=0;
};
struct Rules {
    virtual ~Rules()=default;
    virtual const AbilityDef* ability(SkillId id)const=0;
    // friendly=true means support; false means attack. Origin and target
    // are physically in the SAME space (Battle additionally enforces it).
    virtual bool permission(const FighterView&,const FighterView&,bool friendly)const=0;
    virtual bool los(const FighterView&,const FighterView&)const=0;
    virtual bool equipment(const FighterView&,const AbilityDef&)const{return true;}
    virtual bool learned(const FighterView&,const AbilityDef&)const{return true;}
};
enum class CommandKind:uint8_t { Select,Clear,AutoOn,AutoOff,Cast,Cancel };
struct Request {
    Ref source{},target{};
    uint64_t serial=0;
    CommandKind kind=CommandKind::Select;
    SkillId ability=0;
};
enum class SubmitCode:uint8_t { queued,replay,stale,queue_full,invalid };
enum class RejectReason:uint8_t {
    none,invalid_target,dead,wrong_space,forbidden,out_of_range,no_los,
    no_resource,cooldown,busy,stunned,silenced,disarmed,bad_equipment,
    unknown_ability,level,wrong_class,moving,stale,invalid_command,interrupted
};
enum class EventKind:uint8_t { selected,auto_changed,cast_start,cast_cancel,hit,heal,status,threat,death,rejected };
struct Event {
    uint64_t id=0,tick=0,serial=0;
    EventKind kind=EventKind::rejected;
    Ref source{},target{};
    SkillId ability=0;
    int amount=0;
    RejectReason reason=RejectReason::none;
    EffectKind effect=EffectKind::none;
};
struct Cooldown {SkillId ability=0;uint64_t ready=0;};
struct Status {
    EffectKind kind=EffectKind::none;
    Ref source{};
    uint64_t end_tick=0,next_tick=0;
    int bp=0,amount=0; // shield remaining or DoT amount; both nonnegative.
    SkillId ability=0;
};
struct Pending {
    Ref target{};
    SkillId ability=0;
    uint64_t serial=0,finish_tick=0;
    int base_damage=0;
    bool automatic=false,active=false;
    uint64_t stats_revision=0;
    int auto_range=0,auto_damage_bp=0;
    spatial::FixedAim fixed_aim{};
};
struct Snapshot {
    Ref selected{},auto_target{};
    Pending cast{};
    uint64_t gcd_ready=0,auto_ready=0,in_combat_until=0,last_serial=0;
    bool dead=false;
    std::vector<Cooldown> cooldowns;
    std::vector<Status> effects;
};
}
