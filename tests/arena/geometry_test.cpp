#include "../../native/arena/geometry.hpp"
#include <cassert>
#include <cmath>
#include <iostream>
using namespace mmo;
using namespace arena;
int main(){
    assert(origin_x>FW&&origin_y>FH&&clear(spawn(false))&&clear(spawn(true)));
    for(int y=0;y<height;++y)for(int x=0;x<width;++x)
        assert(cell_clear(x,y)==cell_clear(width-1-x,height-1-y));
    auto pos=[](double x,double y){return Vec{origin_x+x,origin_y+y};};
    assert(!clear(pos(.5,8.5))&&!clear(pos(8.5,5.5))&&!clear(pos(15.5,11.5)));
    assert(los(pos(4.5,8.5),pos(19.5,8.5)));
    assert(!los(pos(4.5,5.5),pos(12.5,5.5)));
    assert(!los(pos(13.5,11.5),pos(18.5,11.5)));
    auto p=move(pos(7.7,5.5),{10,0});
    assert(p.x<origin_x+8&&clear(p));
    p=move(pos(18.5,8.5),{100,0});
    assert(p.x<origin_x+23&&clear(p));
    auto way=path(pos(4.5,5.5),pos(12.5,5.5));
    assert(!way.empty());
    Vec a=pos(4.5,5.5);
    for(Vec target:way){
        Vec d=target-a;
        a=move(a,d);assert(clear(a)&&std::hypot(a.x-target.x,a.y-target.y)<.02);
    }
    assert(std::hypot(a.x-(origin_x+12.5),a.y-(origin_y+5.5))<.02);
    assert(path(pos(4.5,5.5),pos(8.5,5.5)).empty());
    std::cout<<"ARENA GEOMETRY: symmetric spawns and 432 cells, actual wall/pillar collision, clear/blocked LOS, bounded motion/path PASS\n";
}
