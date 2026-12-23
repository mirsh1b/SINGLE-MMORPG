#include "../native/core/sight.hpp"
#include <cassert>
#include <iostream>
#include <limits>
using namespace mmo;
int main(){
    Terrain t;assert(!line_of_sight(t,{-1,0},{0,0}));
    assert(!line_of_sight(t,{10,10},{std::numeric_limits<double>::quiet_NaN(),10}));
    size_t closed=0,clear=0;
    for(const auto&r:t.interiors()){
        Vec a{r.door_x+.5,r.door_y+.5};assert(line_of_sight(t,a,a));
        assert(line_of_sight(t,a+Vec{0,1.},a+Vec{0,-1.}));
        for(int i=1;i<r.w-1;i++){
            Vec out{r.x+i+.5,r.door_y+1.5}, in=out+Vec{0,-2.};
            if(sight_blocker(t.fine(int(out.x),int(out.y)))||sight_blocker(t.fine(int(in.x),int(in.y))))continue;
            bool expected=(int(out.x)==r.door_x||int(out.x)==r.door_x-1);
            assert(line_of_sight(t,out,in)==expected&&line_of_sight(t,in,out)==expected);
            expected?++clear:++closed;
        }
    }
    assert(clear>=14&&closed>=100);
    std::cout<<"World LOS: "<<clear<<" passages and "<<closed<<" solid wall sections in both directions.\n";
}
