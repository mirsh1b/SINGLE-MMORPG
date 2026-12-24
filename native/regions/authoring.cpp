#include "authoring.hpp"
#include <cmath>

namespace mmo {
Region RegionWriter::biome(int x,int y)const{
    if(x<0||y<0||x>=FW||y>=FH)return Region::sea;
    return land_.region(x/SCALE,y/SCALE);
}
bool RegionWriter::owns(int x,int y)const{
    auto r=biome(x,y);if(r==Region::sea)return false;
    bool west=(r==Region::green&&y/SCALE<143)||r==Region::frost;
    return (side_==WorldSide::west)==west;
}
uint32_t RegionWriter::noise(int x,int y,uint32_t salt)const{
    return mix(uint32_t(x)*73856093u ^ uint32_t(y)*19349663u ^ salt*83492791u);
}
bool RegionWriter::place(int x,int y,int slot,int w,int h,bool solid){
    if(slot<0||slot>=12||w<1||w>4||h<1||h>3||count_>=6000)return false;
    if(x<0||y<0||x+w>FW||y+h>FH)return false;
    // Keep existing towns, future interiors, interaction points and approaches free.
    for(const auto&s:land_.landmarks()){
        Vec c=local(s.x,s.y);int rx=s.kind==SiteKind::town?39:5,ry=s.kind==SiteKind::town?32:5;
        if(x<=c.x+rx&&x+w>c.x-rx&&y<=c.y+ry&&y+h>c.y-ry)return false;
    }
    for(int j=y;j<y+h;j++)for(int i=x;i<x+w;i++){
        auto t=tile(i,j);
        if(!owns(i,j)||occupied_.count(j*FW+i))return false;
        // Never paint over a landmark, road, bridge, coast, building, or designated gateway.
        if(t!=Tile::grass&&t!=Tile::forest&&t!=Tile::dirt&&t!=Tile::sand&&t!=Tile::snow&&t!=Tile::ash)return false;
        if(solid&&(i%SCALE==SCALE/2||j%SCALE==SCALE/2))return false;
    }
    for(int j=y;j<y+h;j++)for(int i=x;i<x+w;i++){
        int k=j*FW+i;occupied_.insert(k);
        if(solid){land_.under_.push_back({k,land_.fine_[k]});land_.fine_put(i,j,Tile::wild_solid);}
    }
    int base=side_==WorldSide::west?32:48;
    land_.buildings_.push_back({x,y,w,h,base+slot});++count_;return true;
}
void Terrain::regional_dress(){
    RegionWriter west(*this,WorldSide::west),east(*this,WorldSide::east);
    author_west(west);author_east(east);
}
}
