#pragma once
#include "../regions/progression.hpp"
#include <array>
#include <string>
#include <vector>
#include <set>
#include <map>
namespace mmo { class World; namespace encounter { class Encounter; } }
namespace mmo::creatures {
struct Species {std::string key,name;};
struct Den {int x,y,kind,low,high,members,leash,respawn_seconds;GrowthZone zone;};
struct Creature {
    uint32_t id{}; int kind{},den{},level{},facing=1; Vec home{},pos{},goal{};
    uint64_t next{};uint32_t moves{};bool walking=false;
};
class Population;
class CampWriter {
public:
    CampWriter(Population& p,const Terrain& t,bool east):p_(p),land_(t),east_(east){}
    bool species(int slot,const char* key,const char* localized_name);
    bool camp(int x,int y,int slot,int low,int high,int members=2,int roam=4,int respawn_seconds=0);
private:
    Population& p_;const Terrain& land_;bool east_;
};
class Population {
    friend class CampWriter;
    friend class ::mmo::encounter::Encounter;
    friend class ::mmo::World; // Transactional shared checkpoint staging.
    uint32_t seed_;
    std::array<Species,8> species_{};
    std::vector<Den> dens_;
    std::vector<Creature> members_;
public:
    Population(const Terrain&,uint32_t seed);
    void step(const Terrain&,uint64_t time,const std::set<uint32_t>* blocked=nullptr,const std::map<uint32_t,int>* speed_bp=nullptr);
    const auto& species()const{return species_;}
    const auto& dens()const{return dens_;}
    const auto& living()const{return members_;}
};
void spawn_west(CampWriter&);void spawn_east(CampWriter&);
void spawn_starter(CampWriter&,const Terrain&,const std::vector<Den>&);
}
