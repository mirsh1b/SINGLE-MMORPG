#include "authoring.hpp"
#include "../core/starter_villages.hpp"
#include <algorithm>
#include <cmath>
namespace mmo::creatures {
void spawn_starter(CampWriter& w,const Terrain&t,const std::vector<Den>& dens){
    struct Candidate{int x,y;uint32_t key;};
    for(auto&v:starter_villages){
        const auto origin=local(v.site.x,v.site.y);
        std::vector<Candidate> options;
        for(int dy=-15;dy<=15;++dy)for(int dx=-15;dx<=15;++dx){
            int d2=dx*dx+dy*dy;
            if(d2<64||d2>225)continue;
            int x=int(origin.x)+dx*SCALE,y=int(origin.y)+dy*SCALE;
            if(x<12||y<12||x>=FW-12||y>=FH-12||
               growth_zone(t.region(x/SCALE,y/SCALE),x/SCALE,y/SCALE)!=GrowthZone::starter||
               !t.clear({x+.5,y+.5}))continue;
            // Keep the entire possible combat leash outside the protected
            // town and inside the intended starter band, never on a coast.
            bool safe=true;
            for(int j:{-12,0,12})for(int i:{-12,0,12})
                if(growth_zone(t.region((x+i)/SCALE,(y+j)/SCALE),(x+i)/SCALE,(y+j)/SCALE)!=GrowthZone::starter||
                   t.fine(x+i,y+j)==Tile::water||safe_village({x+i+.5,y+j+.5}))safe=false;
            if(!safe)continue;
            uint32_t hash=mix(uint32_t(y*FW+x)^v.id);
            options.push_back({x,y,uint32_t(d2*1000)+hash%1000});
        }
        std::sort(options.begin(),options.end(),[](auto&a,auto&b){return a.key==b.key?(a.y==b.y?a.x<b.x:a.y<b.y):a.key<b.key;});
        int added=0;
        for(auto&opt:options){
            if(added>=12)break;
            bool spaced=true;
            for(auto&den:dens)if(distance({opt.x+.5,opt.y+.5},{den.x+.5,den.y+.5})<27){spaced=false;break;}
            if(!spaced||t.path(origin,{opt.x+.5,opt.y+.5}).empty())continue;
            // Repeated low-level groups plus progressively tougher variants.
            constexpr int low[]={1,1,1,2,2,3,4,4,5,6,7,8};
            constexpr int high[]={2,3,3,4,4,5,6,7,7,8,9,10};
            if(w.camp(opt.x,opt.y,added%2,low[added],high[added],8,10,0))++added;
        }
    }
}
}
