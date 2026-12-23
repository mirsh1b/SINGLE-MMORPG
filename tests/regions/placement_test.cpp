#include "../../native/regions/authoring.hpp"
#include <cassert>
#include <array>
#include <iostream>
using namespace mmo;
int main(){
    Terrain t;RegionWriter west(t,WorldSide::west),east(t,WorldSide::east);
    for(auto marker:std::array<std::pair<Vec,GrowthZone>,7>{{{local(105,96),GrowthZone::starter},
        {local(87,111),GrowthZone::forest},{local(218,139),GrowthZone::desert},
        {local(133,34),GrowthZone::north},{local(219,47),GrowthZone::volcanic},
        {local(210,97),GrowthZone::cursed},{local(181,96),GrowthZone::frontier}}}){
        assert(west.zone(marker.first.x,marker.first.y)==marker.second);
    }
    assert(west.zone(local(216,97).x,local(216,97).y)==GrowthZone::desert);
    assert(rule(GrowthZone::cursed).high==100&&rule(GrowthZone::frontier).low==0);
    assert(disputed(t.region(144,96),144,96)&&!disputed(t.region(216,97),216,97));
    assert(!west.owns(-1,0)&&!east.owns(FW,FH));
    for(auto site:sites()){
        Vec c=local(site.x,site.y);
        assert(!west.place(c.x,c.y,0)&&!east.place(c.x,c.y,1));
    }
    int checked=0;
    for(int y=1;y<FH;y+=11)for(int x=1;x<FW;x+=13){
        auto a=west.owns(x,y),b=east.owns(x,y);
        assert(!(a&&b));
        if(t.fine(x,y)==Tile::water||t.fine(x,y)==Tile::bridge||t.fine(x,y)==Tile::road){
            assert(!west.place(x,y,0)&&!east.place(x,y,0));++checked;
        }
    }
    bool solid=false,soft=false;
    for(int y=620;y<730&&!soft;y++)for(int x=370;x<570&&!soft;x++){
        Tile old=t.fine(x,y);
        if(!solid&&west.place(x,y,0,2,1,true)){
            assert(!t.walkable(x,y)&&!t.walkable(x+1,y)&&t.surfaces()[y*FW+x]==uint8_t(old));
            assert(!west.place(x,y,1));solid=true;continue;
        }
        if(solid&&west.place(x,y,1,1,1,false)){
            assert(t.fine(x,y)==old&&t.walkable(x,y)&&!west.place(x,y,1));soft=true;
        }
    }
    assert(solid&&soft&&checked>500);
    std::cout<<"REGION CONTRACT: "<<checked<<" protected water/bridge/road tiles; owners, overlap, solid and soft pieces passed\n";
}
