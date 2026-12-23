#include "../native/core/world.hpp"
#include <cassert>
#include <iostream>
#include <set>
using namespace mmo;
int main(){World w(8);auto& t=w.terrain();auto plaza=local(105,96);
 assert(t.interiors().size()==7);std::set<uint32_t> ids;int places=0;
 for(auto& room:t.interiors()){
    assert(ids.insert(room.id).second);places+=int(room.seats.size());
    std::cerr<<"room "<<room.id<<" ";
    auto stop=Vec{room.stop_x+.5,room.stop_y+.5};
    assert(!t.path(plaza,stop).empty()&&!t.path(stop,plaza).empty()&&room.seats.size()>=30);
    for(auto [x,y]:room.seats){
        auto pos=Vec{x+.5,y+.5};assert(t.clear(pos)&&!t.path(stop,pos).empty()&&!t.path(pos,stop).empty());
    }
    assert(w.go_to(stop));for(int i=0;i<2000&&distance(w.people()[0].pos,stop)>.2;i++)w.tick();
    assert(distance(w.people()[0].pos,stop)<.2);assert(w.go_to(plaza));
    for(int i=0;i<2000&&distance(w.people()[0].pos,plaza)>.2;i++)w.tick();
    assert(distance(w.people()[0].pos,plaza)<.2);std::cerr<<room.seats.size()<<" places, walking entry and exit PASS\n";
 }
 assert(places>=224);
}
