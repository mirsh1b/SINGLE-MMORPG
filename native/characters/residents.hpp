#pragma once
#include "../combat/personality.hpp"
#include <array>
#include <cstdint>
#include <string_view>
namespace mmo::characters {
constexpr uint32_t first_resident=2,last_resident=2000;
constexpr size_t resident_count=last_resident-first_resident+1;
// Decision making only. Never used in combat stats, rewards or matchmaking.
struct PlaySkills {
    uint8_t reaction,positioning,rotation,resources,tactics,teamwork,persistence;
};
PlaySkills play_skills(uint32_t id);
struct ResidentIdentity {
    uint32_t id;
    const char* name;
    uint8_t job; // fixed: 0 warrior, 1 ranger, 2 mage, 3 greatsword; all begin at level one
    uint16_t village; // 0 = original Lipovets; 1601..1606 = real starter villages
    uint16_t birth_x,birth_y; // centers at +0.5 fine tiles
    uint16_t login_ordinal;
    combat::ai::Personality traits; // canonical v1, immutable across camera/save/run
    uint8_t ambition,thrift,trust,pvp,craft;
};
const std::array<ResidentIdentity,resident_count>& residents();
const ResidentIdentity* resident(uint32_t id);
std::string_view resident_name(uint32_t id);
}
