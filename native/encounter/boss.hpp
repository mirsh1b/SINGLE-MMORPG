#pragma once
#include "../combat/ai.hpp"

namespace mmo::encounter::boss {
using combat::SkillId;
// Stable authored species and skill IDs. Do not repurpose the old slam or
// guard IDs: active casts/cooldowns in prior saves still refer to them.
constexpr int basalt_sentinel_species=6;
constexpr SkillId slam=1097,guard=1098,fracture=1201,eruption=1202;
enum class Phase:uint8_t { inactive,armored,fractured,overheated };
bool is_sentinel(int species) noexcept;
Phase phase(int hp,int max_hp) noexcept;
SkillId assault(Phase) noexcept;
bool phase_skill(SkillId) noexcept;
bool learned(int species,int hp,int max_hp,SkillId) noexcept;
const combat::AbilityDef* ability(SkillId) noexcept; // new phase skills only
const char* phase_name(Phase) noexcept;

struct Telegraph {
    SkillId skill=0;
    Phase cast_phase=Phase::inactive;
    int radius_centi=0;
    uint16_t cast_ticks=0;
    uint64_t finish_tick=0;
    const char* name_ru="";
    explicit operator bool() const noexcept {return skill!=0;}
};
// Authoritative pending casts are already checkpointed by Battle. This read
// is valid for a viewer entering range halfway through a cast or after load;
// the warning cannot emerge on a rejected request or survive a cancellation.
Telegraph telegraph(combat::Ref,const combat::Snapshot&,uint64_t tick);
// Shares all existing aggro, movement, leash, guard, serial and cooldown
// policy. Only the sentinel's special lookup changes according to live HP.
combat::ai::Decision mob_policy(combat::ai::Brain&,const combat::ai::Unit&,const combat::ai::Context&);
}
