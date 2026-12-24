#include "birthplace.hpp"
#include <algorithm>
#include <cmath>
namespace mmo {
Vec birthplace(const Terrain&t,const std::vector<Actor>&existing,unsigned i,uint32_t seed){
    constexpr Vec starts[]={{-2,3},{-8,3},{8,4},{-3,-1},{6,-3},{-11,-2},{5,7},{-5,6},{10,1}};
    const auto& home=t.landmarks()[mix(seed+i)%t.landmarks().size()];
    Vec center=i<9?local(105,96)+starts[i]:local(home.x,home.y);
    auto spaced=[&](Vec p){return t.clear(p)&&std::none_of(existing.begin(),existing.end(),[&](const Actor& a){return distance(a.pos,p)<1.9;});};
    // Keep the first published nine positions exactly; subsequent actors get
    // stable, separate homes around the continent's physically reachable sites.
    if(i>=9){
        for(unsigned n=0;n<128;n++){
            uint32_t h=mix(seed+313*i+19937*n);
            auto d=Vec{double(int(h%37)-18),double(int((h>>16)%37)-18)};
            Vec p=center+d;if(!spaced(p))continue;
            int steps=int(std::ceil(distance(d,{})*2));bool connected=true;
            for(int s=1;s<=steps&&connected;s++)connected=t.clear(center+d*(double(s)/steps));
            if(connected)return p;
        }
    }
    for(int r=0;r<=(i<9?7:35);r++)for(int dy=-r;dy<=r;dy++)for(int dx=-r;dx<=r;dx++){
        if(std::max(std::abs(dx),std::abs(dy))!=r)continue;
        Vec p=center+Vec{double(dx),double(dy)};
        if(spaced(p)&&(i<9||!t.path(center,p).empty()))return p;
    }
    return t.clear(center)?center:local(105,96);
}
}
