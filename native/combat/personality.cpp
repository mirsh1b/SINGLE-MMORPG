#include "personality.hpp"
#include "../characters/residents.hpp"
#include <algorithm>
namespace mmo::combat::ai {
namespace {
uint64_t scramble(uint64_t x){
    x+=0x9e3779b97f4a7c15ull;
    x=(x^(x>>30))*0xbf58476d1ce4e5b9ull;
    x=(x^(x>>27))*0x94d049bb133111ebull;
    return x^(x>>31);
}
int roll(uint64_t k,uint64_t t,uint64_t salt){return int(scramble(k^scramble(t)^salt)%100);}
uint8_t trait(uint64_t k,uint64_t salt){return uint8_t(12+scramble(k^salt)%77);}
}
Personality personality(uint64_t seed,uint32_t id,uint32_t version){
    // Canonical resident identities are literal authored records, not
    // generated each time the world starts or a profile is selected.
    if(version==personality_version)if(auto*r=characters::resident(id))return r->traits;
    // Fallback for nonresident subjects and independent test/version probes.
    // Saved version remains v1 after migration: do not regenerate existing
    // inhabitants using a new trait algorithm merely because UI changed.
    Personality p;p.version=version;
    p.key=scramble(scramble(seed)^uint64_t(id)^uint64_t(version)*0x82a2b175229d6a5bull);
    p.bravery=trait(p.key,11);p.greed=trait(p.key,23);p.caution=trait(p.key,37);
    p.sociability=trait(p.key,41);p.farming=trait(p.key,53);p.trade=trait(p.key,67);
    p.exploring=trait(p.key,79);p.tavern=trait(p.key,97);
    return p;
}
int retreat_hp_percent(const Personality& p){
    return std::clamp(28+int(p.caution)/3-int(p.bravery)/5,17,57);
}
int recover_energy_percent(const Personality& p){
    return std::clamp(16+int(p.caution)/4-int(p.bravery)/10,12,39);
}
int maximum_level_gap(const Personality& p){
    return std::clamp(1+(int(p.bravery)-int(p.caution)/2)/24,0,4);
}
int sell_threshold(const Personality& p){
    // Commercially-minded NPCs return sooner to convert goods; greed delays
    // travel if they prefer gathering rather than rapid sales.
    return std::clamp(5+int(p.greed)/25-int(p.trade)/23,2,9);
}
bool prefers_farm(const Personality& p,uint64_t tick,int hp,int energy,int pace){
    if(hp<=retreat_hp_percent(p)||energy<=recover_energy_percent(p))return false;
    int chance=std::clamp(22+int(p.farming)/2+int(p.bravery)/4-int(p.trade)/5+(pace-50)/2,10,95);
    return roll(p.key,tick/20,0xfab3d38eull)<chance;
}
bool prefers_tavern(const Personality& p,uint64_t tick,int energy,int nearby){
    int chance=std::clamp(8+int(p.tavern)/3+int(p.sociability)/4+
        std::max(0,70-energy)/5+std::min(nearby,12)*int(p.sociability)/45,10,75);
    return roll(p.key,tick/20,0x71a1b0ull)<chance;
}
double peaceful_site_bias(const Personality& p,bool town,bool quarry,bool cavern,double dist){
    double taste=town?double(p.trade):cavern?double(p.bravery):quarry?double(p.farming):double(p.exploring);
    // Negative score favors a preferred site; exploration reduces but never
    // erases the physical travel cost. No teleport/exclusive routes.
    return -taste*.035+dist*(.16-double(p.exploring)*.0015);
}
}
