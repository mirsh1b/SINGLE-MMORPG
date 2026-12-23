#pragma once
#include "progression.hpp"
#include <cstdint>
#include <unordered_set>

namespace mmo {
enum class WorldSide { west, east };

// Input coordinates are fine tiles (32 world pixels); x,y is the NW footprint.
// A slot is a 64x64 atlas cell with its south-edge pivot at source (32,58).
// Mutations are transactional: a failed proposal does not touch any cell.
class RegionWriter {
public:
    RegionWriter(Terrain& land,WorldSide side):land_(land),side_(side){}
    bool owns(int x,int y)const;
    Tile tile(int x,int y)const{return land_.fine(x,y);}
    Region biome(int x,int y)const;
    GrowthZone zone(int x,int y)const{return growth_zone(biome(x,y),x/SCALE,y/SCALE);}
    uint32_t noise(int x,int y,uint32_t salt)const;
    bool place(int x,int y,int slot,int w=1,int h=1,bool solid=true);
    int count()const{return count_;}
private:
    Terrain& land_;
    WorldSide side_;
    int count_=0;
    std::unordered_set<int> occupied_;
};
void author_west(RegionWriter&);
void author_east(RegionWriter&);
}
