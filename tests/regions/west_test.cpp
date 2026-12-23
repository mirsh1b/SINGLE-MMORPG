#include "../../native/regions/authoring.hpp"
#include <iostream>
#include <cassert>
#include <array>
#include <set>
#include <cmath>
using namespace mmo;
int main(){
    Terrain t;
    std::array<int,12> count{};
    constexpr bool solid[]={true,true,true,true,false,true,true,true,true,false,false,false};
    std::set<int> seen;
    auto surface=t.surfaces();
    int frost=0,green=0;
    for(const auto& b:t.buildings())if(b.style>=32&&b.style<44){
        int slot=b.style-32;count[slot]++;
        auto biome=t.region(b.x/SCALE,b.y/SCALE);
        assert(biome==Region::frost||(biome==Region::green&&b.y/SCALE<143));
        if(biome==Region::frost){assert(slot<6);frost++;}else{assert(slot>=6);green++;}
        assert(b.x>=0&&b.y>=0&&b.x+b.w<=FW&&b.y+b.h<=FH);
        for(int dy=0;dy<b.h;dy++)for(int dx=0;dx<b.w;dx++){
            int x=b.x+dx,y=b.y+dy,k=y*FW+x;
            assert(seen.insert(k).second);
            assert(t.walkable(x,y)!=solid[slot]);
            Tile base=Tile(surface[k]);
            assert(base==Tile::grass||base==Tile::forest||base==Tile::snow||base==Tile::dirt);
            if(solid[slot])assert(x%8!=4&&y%8!=4);
        }
    }
    for(int i=0;i<12;i++){std::cout<<"slot "<<i<<": "<<count[i]<<'\n';assert(count[i]>0);}
    assert(green>=100&&frost>=100&&green+frost<=6000);
    for(const auto& site:sites()){
       Vec goal=local(site.x,site.y),before=local(105,96);
       auto path=t.path(before,goal);assert(!path.empty());
       double len=0;
       for(auto point:path){
          auto d=distance(before,point);int n=std::max(1,int(std::ceil(d*2)));
          for(int k=0;k<=n;k++)assert(t.clear(before+(point-before)*(double(k)/n)));
          len+=d;before=point;
       }
       assert(distance(before,goal)<.01);
       std::cout<<site.name<<" route cells="<<len<<'\n';
    }
    Terrain again;size_t a=0;
    for(const auto& b:t.buildings())if(b.style>=32&&b.style<44){
        while(a<again.buildings().size()&&(again.buildings()[a].style<32||again.buildings()[a].style>=44))a++;
        assert(a<again.buildings().size());
        auto other=again.buildings()[a++];assert(b.x==other.x&&b.y==other.y&&b.style==other.style&&b.w==other.w&&b.h==other.h);
    }
    std::cout<<"REGION WEST PASS: frost="<<frost<<", green="<<green<<", footprints="<<seen.size()<<", 15 reachable sites; reproducible placement\n";
}
