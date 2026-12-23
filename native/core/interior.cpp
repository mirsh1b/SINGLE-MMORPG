#include "terrain.hpp"
#include <array>

namespace mmo {
bool Terrain::tavern(int x,int y) {
    // Existing northwestern inn lot. Contiguous 24x18 world cells,
    // a broad southern door on the sector gateway; no secondary scene.
    Interior room{1,Facility::tavern,x,y,24,18,x+12,y+17,x+12,y+14,{},{}};
    for(int j=0;j<room.h;++j)for(int i=0;i<room.w;++i){
        auto t=fine(x+i,y+j);
        if(t==Tile::water||t==Tile::bridge||t==Tile::house||t==Tile::walls)return false;
    }
    for(int j=0;j<room.h;++j)for(int i=0;i<room.w;++i){
        bool boundary=i==0||j==0||i==room.w-1||j==room.h-1;
        bool doorway=(i==11||i==12)&&j==room.h-1;
        fine_put(x+i,y+j,boundary&&!doorway?Tile::walls:Tile::room_floor);
    }
    auto prop=[&](int i,int j,int w,int h,Furnishing kind){room.furnishing.push_back({x+i,y+j,w,h,kind});};
    prop(3,2,7,2,Furnishing::bar);
    prop(20,2,2,2,Furnishing::fireplace);
    prop(1,2,1,2,Furnishing::wardrobe);
    prop(12,2,2,2,Furnishing::cask);
    prop(20,10,2,2,Furnishing::bench);
    for(int j:{7,12})for(int i:{3,8,17}){
        prop(i,j,2,2,Furnishing::table);
        for(auto p:std::array<std::pair<int,int>,5>{{{i-1,j},{i+2,j},{i,j-1},{i+1,j-1},{i,j+2}}})
            room.seats.emplace_back(x+p.first,y+p.second);
    }
    for(auto p:room.furnishing){
        for(int dy=0;dy<p.h;dy++)for(int dx=0;dx<p.w;dx++)
            fine_put(p.x+dx,p.y+dy,Tile::furniture);
    }
    // A readable paved forecourt connects the broad doorway to the street.
    // Avoid future decorative trees showing in front of the opening.
    for(int j=1;j<=6;j++)for(int i=-3;i<=3;i++){
        int xx=room.door_x+i,yy=room.door_y+j;
        auto t=fine(xx,yy);
        if(t!=Tile::water&&t!=Tile::bridge&&t!=Tile::house&&t!=Tile::walls)
            fine_put(xx,yy,Tile::paving);
    }
    interiors_.push_back(std::move(room));
    return true;
}
}
