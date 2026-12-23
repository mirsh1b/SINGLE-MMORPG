#pragma once
#include "../core/world.hpp"
#include <array>
#include <optional>
#include <string>
#include <string_view>

namespace mmo::characters {
constexpr size_t slot_count=5;
struct Slot {
    bool occupied=false;
    std::string name;
    Job job=Job::warrior;
    int level=1,xp=0,gold=10,hp=120,energy=60,goods=0;
    int gear_hp=0,gear_mp=0;
    std::optional<Vec> pos;
};
bool valid_name(std::string_view);
// ASCII/Russian alphabet comparison without platform locale; e.g. Ёж/ёж.
std::string normalized_name(std::string_view);
bool valid_slot(const Slot&);

struct Roster {
    std::array<Slot,slot_count> slots{};
    int active=-1;
    bool create(int slot,std::string_view name,Job job);
    bool select(int slot);
    const Slot* current() const;
    // Capture only authoritative player (Actor.id == 1); other actors never become selectable.
    bool capture(const Actor&);
    // Applies progression and wallet to the one player; checks position against the real terrain.
    bool restore(Actor&,const Terrain&) const;
};
bool valid(const Roster&);
std::string encode(const Roster&);
bool decode(std::string_view,Roster&);
}
