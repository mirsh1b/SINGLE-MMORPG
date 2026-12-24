#include "starter_villages.hpp"
#include <algorithm>
#include <array>
#include <cmath>
namespace mmo {
void Terrain::village_district(const Site& s){
    auto c=local(s.x,s.y);int cx=int(c.x),cy=int(c.y);
    // Physically open, well-connected hamlet: four avenues, a common green,
    // a well, fields and several independent collision-backed house lots.
    for(int y=cy-27;y<=cy+27;++y)for(int x=cx-32;x<=cx+32;++x){
        if(fine(x,y)==Tile::water||fine(x,y)==Tile::bridge)continue;
        int dx=x-cx,dy=y-cy;
        bool street=std::abs(dx)<=2||std::abs(dy)<=2||std::abs(std::abs(dx)-24)<=1||std::abs(std::abs(dy)-18)<=1;
        bool common=std::abs(dx)<=10&&std::abs(dy)<=8;
        fine_put(x,y,common?Tile::plaza:street?Tile::road:Tile::grass);
    }
    auto building=[&](int dx,int dy,int w,int h,int style){
        int x=cx+dx,y=cy+dy;
        for(int j=0;j<h;++j)for(int i=0;i<w;++i)
            if(!walkable(x+i,y+j)||fine(x+i,y+j)==Tile::plaza||fine(x+i,y+j)==Tile::road)return;
        for(int j=0;j<h;++j)for(int i=0;i<w;++i){
            int k=(y+j)*FW+x+i;under_.push_back({k,fine_[k]});fine_put(x+i,y+j,Tile::house);
        }
        buildings_.push_back({x,y,w,h,style});
    };
    constexpr std::array<std::array<int,5>,15> lots{{
        {{-19,-14,6,4,0}},{{13,-14,6,4,1}},{{-19,10,6,4,2}},{{13,10,6,4,3}},
        {{-30,-9,4,3,2}},{{27,-10,4,3,3}},{{-30,7,4,3,3}},{{27,7,4,3,2}},
        {{-16,-24,4,3,3}},{{11,-24,4,3,2}},{{-17,21,4,3,2}},{{12,21,4,3,3}},
        {{-8,-14,3,2,4}},{{5,-14,3,2,5}},{{6,10,2,2,6}}
    }};
    for(auto& lot:lots)building(lot[0],lot[1],lot[2],lot[3],lot[4]);
    // Nonblocking little agrarian gardens; neither houses nor bushes
    // interrupt native crossroads or the sector-centre gateways.
    for(int sy:{-1,1})for(int sx:{-1,1})for(int dy=6;dy<14;dy+=3)for(int dx=13;dx<17;dx+=3){
        int x=cx+sx*dx,y=cy+sy*dy;
        if(fine(x,y)==Tile::grass&&x%SCALE!=4&&y%SCALE!=4)fine_put(x,y,Tile::dirt);
    }
}
}
