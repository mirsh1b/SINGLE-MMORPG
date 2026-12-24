#include "layout_migration.hpp"
#include "starter_villages.hpp"
#include <cmath>
#include <limits>
namespace mmo {
bool repair_layout_point(const Terrain& legacy,const Terrain& upgraded,Vec& p){
    if(!legacy.clear(p))return false;
    if(upgraded.clear(p))return true;
    if(!safe_village(p))return false;
    Vec best{};double score=std::numeric_limits<double>::infinity();
    int cx=int(p.x),cy=int(p.y);
    for(int y=cy-8;y<=cy+8;++y)for(int x=cx-8;x<=cx+8;++x){
        Vec q{x+.5,y+.5};double gap=distance(q,p);
        if(gap>8||gap>=score||!upgraded.clear(q)||!legacy.clear(q))continue;
        best=q;score=gap;
    }
    if(!std::isfinite(score))return false;
    p=best;return true;
}
}
