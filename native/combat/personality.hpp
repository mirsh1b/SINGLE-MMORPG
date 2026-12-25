#pragma once
#include <cstdint>
namespace mmo::combat::ai {
constexpr uint32_t personality_version=1;
struct Personality {
    uint64_t key=0;uint32_t version=personality_version;
    uint8_t bravery=50,greed=50,caution=50,sociability=50,
            farming=50,trade=50,exploring=50,tavern=50;
};
// Immutable identity: stable player-like ID and shared world seed, never camera,
// selected profile/current life number, process PRNG, or current position.
Personality personality(uint64_t world_seed,uint32_t actor_id,uint32_t version=personality_version);
int retreat_hp_percent(const Personality&);
int recover_energy_percent(const Personality&);
int maximum_level_gap(const Personality&);
int sell_threshold(const Personality&);
bool prefers_farm(const Personality&,uint64_t plan_tick,int health_pct,int energy_pct,int pace=50);
bool prefers_tavern(const Personality&,uint64_t plan_tick,int energy_pct,int actual_nearby_people);
double peaceful_site_bias(const Personality&,bool town,bool quarry,bool cavern,double walking_distance);
}
