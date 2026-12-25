#pragma once
#include "types.hpp"
#include <array>
#include <cstdint>

namespace mmo::combat {
// Stable IDs; 0 belongs to the resolver's basic attack and Q remains World
// movement. Unimplemented future abilities have no runtime catalog entries.
enum class ClassSkillId : SkillId {
    warrior_heavy=101,warrior_guard=102,warrior_challenge=103,warrior_bash=104,warrior_cover=105,
    ranger_precise=201,ranger_snare=202,ranger_mark=203,ranger_disrupt=204,ranger_dodge=205,
    mage_fire=301,mage_ward=302,mage_heal=303,mage_ice=304,mage_cleanse=305,
    greatsword_sweep=401,greatsword_bleed=402,greatsword_break=403,greatsword_execute=404,greatsword_parry=405,
};

struct ClassSkill {
    AbilityDef ability;
    const char* name_ru;
    const char* detail_ru;
};
constexpr int class_skill_count=5;
const std::array<SkillId,class_skill_count>* class_skill_ids(uint8_t job) noexcept;
const ClassSkill* class_skill(SkillId id) noexcept;
const AbilityDef* class_ability(SkillId id) noexcept;
bool class_skill_unlocked(uint8_t job,int level,SkillId id) noexcept;
struct ClassAuto {uint16_t interval_ticks,windup_ticks;int damage_bp;};
const ClassAuto* class_auto(uint8_t job) noexcept;

// XP is in-level progress, never a timer. Level 100 has no next threshold.
// The caller owns committed combat/harvest event uniqueness, share validation,
// and atomic persistence/credit. These helpers do not mutate Actor or an economy.
constexpr int max_character_level=100;
int xp_to_next(int level) noexcept;
struct ExperienceProgress {
    int level;
    int xp;
    int credited;
    int levels_gained;
    bool valid;
};
ExperienceProgress add_experience(int level,int xp,int64_t qualified_xp) noexcept;
// share_bp is this participant's committed share of the actual PvE death
// reward pool. 0 => no credit; the shared ledger must bound total shares.
int xp_for_defeat(int recipient_level,int creature_level,int share_bp=10000) noexcept;
// Optional proven resource debit/credit only; no site timer or repeat pickup XP.
int xp_for_harvest(int recipient_level,int resource_level,int credited_units) noexcept;
}
