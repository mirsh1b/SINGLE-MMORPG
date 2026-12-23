#include "../../native/core/world.hpp"
#include "../../native/regions/progression.hpp"
#include <cassert>
#include <array>
#include <iostream>
using namespace mmo;
int main() {
    Terrain t;
    std::array<int,12> slot{};
    std::array<int,6> regions{};
    int blessed=0, cursed=0, south=0, desert=0, volcanic=0, solid=0, plants=0;
    for(const auto& b:t.buildings()) {
        if(b.style<48 || b.style>=60)continue;
        int i=b.style-48;
        slot[i]++;
        auto r=t.region(b.x/SCALE,b.y/SCALE);
        regions[int(r)]++;
        if(r==Region::green){south++;assert(b.y/SCALE>=143);}
        if(r==Region::frontier){blessed++;if(growth_zone(r,b.x/SCALE,b.y/SCALE)==GrowthZone::cursed)cursed++;}
        if(r==Region::desert)desert++;
        if(r==Region::volcanic)volcanic++;
        assert(r!=Region::sea && r!=Region::frost);
        for(int y=b.y;y<b.y+b.h;y++)for(int x=b.x;x<b.x+b.w;x++){
            const bool collidable=i!=2&&i!=5&&i!=6;
            assert(t.walkable(x,y)==!collidable);
            if(collidable){solid++;assert(x%8!=4&&y%8!=4);}
            else plants++;
            assert(t.fine(x,y)!=Tile::road&&t.fine(x,y)!=Tile::bridge);
        }
    }
    for(int i=0;i<12;i++){
        std::cout<<"slot "<<i<<": "<<slot[i]<<"\n";
        assert(slot[i]>0);
    }
    std::cout<<"region south/frontier/cursed-subset/desert/volcanic: "<<south<<'/'<<blessed<<'/'<<cursed<<'/'<<desert<<'/'<<volcanic<<" collidable="<<solid<<" plants="<<plants<<"\n";
    assert(south>100&&blessed>250&&cursed>10&&desert>150&&volcanic>150&&solid>1000);
    // Suggest actual clear viewpoints near the authored regional margins.
    for(const auto& site:sites()) {
        if(site.region==Region::frost||(site.region==Region::green&&site.y<143))continue;
        auto center=local(site.x,site.y);
        int score=0,bx=0,by=0;
        for(int y=int(center.y)-64;y<=int(center.y)+64;y+=4)
            for(int x=int(center.x)-64;x<=int(center.x)+64;x+=4) {
                if(t.region(x/8,y/8)!=site.region||!t.clear({x+.5,y+.5}))continue;
                int visible=0;bool road=false;
                for(int yy=y-3;yy<=y+3;yy++)for(int xx=x-3;xx<=x+3;xx++)
                    road|=t.fine(xx,yy)==Tile::road;
                if(!road)continue;
                for(const auto& b:t.buildings())
                    if(b.style>=48&&b.style<60 &&
                      std::abs(b.x-x)<18 && std::abs(b.y-y)<9)visible++;
                if(visible>score && !t.path(center,{x+.5,y+.5}).empty()){score=visible;bx=x;by=y;}
            }
        std::cout<<"frame "<<site.name<<" x="<<bx+.5<<" y="<<by+.5<<" visible regional stamps="<<score<<"\n";
    }
    World w(0);
    for(const auto& s:sites()){
        if(s.region==Region::frost||(s.region==Region::green&&s.y<143))continue;
        auto point=local(s.x,s.y);
        assert(w.go_to(point));
        int ticks=0;
        for(;ticks<10000&&distance(w.people()[0].pos,point)>.2;ticks++){
            auto p=w.people()[0].pos;
            w.tick();
            auto q=w.people()[0].pos;
            assert(distance(p,q)<=stats(Job::warrior,1).speed*World::step_seconds+.00001);
            assert(t.clear(q));
        }
        assert(distance(w.people()[0].pos,point)<.25);
        std::cout<<"actual walker reached "<<s.name<<" in "<<ticks/10.<<" sim sec.\n";
    }
    return 0;
}
