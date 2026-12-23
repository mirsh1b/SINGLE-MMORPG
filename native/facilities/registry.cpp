#include "authoring.hpp"
#include "../core/terrain.hpp"
#include <algorithm>
#include <set>
#include <cstdio>
namespace mmo {
namespace {
struct Lot{uint32_t id;Facility type;int x,y,w,h;void(*author)(facilities::Plan&);};
// Only approved and authored buildings are registered. Bounds are real fine cells.
constexpr Lot lots[]={
    {7,Facility::guild_citadel,828,717,32,22,facilities::citadel},
    {3,Facility::arena_registry,879,747,24,18,facilities::arena},
    {4,Facility::auction,811,781,26,20,facilities::market},
    {5,Facility::stables,781,782,26,18,facilities::stables},
    {6,Facility::guild_office,851,781,26,20,facilities::guild_office},
    {2,Facility::bank,848,747,24,18,facilities::bank},
};
}
void Terrain::city_facilities(){
    auto install=[this](const auto& l)->bool{
        const int right=l.w/2;
        Interior room{l.id,l.type,l.x,l.y,l.w,l.h,l.x+right,l.y+l.h-1,l.x+right,l.y+l.h-3,{},{}};
        facilities::Plan plan{room};l.author(plan);
        auto interior=[&](int x,int y){return x>l.x&&x<l.x+l.w-1&&y>l.y&&y<l.y+l.h-1;};
        if(l.w*l.h<420||room.seats.size()<30||!interior(room.stop_x,room.stop_y))return false;
        std::set<int> occupied,slots;
        for(auto p:room.furnishing)for(int j=0;j<p.h;j++)for(int i=0;i<p.w;i++)
            if(!interior(p.x+i,p.y+j)||!occupied.insert((p.y+j)*FW+p.x+i).second)
                return false;
        for(auto [x,y]:room.seats)if(!interior(x,y)||occupied.count(y*FW+x)||!slots.insert(y*FW+x).second)
            return false;
        if(occupied.count(room.stop_y*FW+room.stop_x))return false;
        for(int j=0;j<l.h;++j)for(int i=0;i<l.w;++i){
            auto t=fine(l.x+i,l.y+j);
            if(t==Tile::water||t==Tile::bridge||t==Tile::walls||t==Tile::room_floor||t==Tile::furniture)
                return false;
        }
        for(int j=0;j<l.h;++j)for(int i=0;i<l.w;++i){
            int x=l.x+i,y=l.y+j;bool edge=i==0||j==0||i==l.w-1||j==l.h-1;
            bool entry=j==l.h-1&&(i==right-1||i==right);
            fine_put(x,y,edge&&!entry?Tile::walls:occupied.count(y*FW+x)?Tile::furniture:Tile::room_floor);
        }
        // Never paint a bridge, an existing wall, or a neighbouring interior with paving.
        for(int dy=1;dy<=7;++dy)for(int dx=-3;dx<=2;++dx){
            int x=room.door_x+dx,y=room.door_y+dy;auto t=fine(x,y);
            if(t!=Tile::water&&t!=Tile::bridge&&t!=Tile::walls&&t!=Tile::room_floor&&t!=Tile::furniture)
                fine_put(x,y,Tile::paving);
        }
        interiors_.push_back(std::move(room));return true;
    };
    std::set<uint32_t> ids;
    for(const auto& lot:lots)if(!ids.insert(lot.id).second||!install(lot))std::fprintf(stderr,"Invalid physical room %u\n",lot.id);
}
}
