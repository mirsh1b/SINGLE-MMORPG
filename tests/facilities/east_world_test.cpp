#include "../../native/core/world.hpp"
#include <cassert>
#include <iostream>
#include <set>
using namespace mmo;
int main(){
    World w(8);
    auto& t=w.terrain();
    auto plaza=local(105,96);
    int facilities=0;
    for(const auto& r:t.interiors()){
        if(r.type!=Facility::auction&&r.type!=Facility::stables)continue;
        facilities++;
        auto stop=Vec{r.stop_x+.5,r.stop_y+.5};
        auto westDoor=Vec{r.door_x-.5,r.door_y+.5};
        auto eastDoor=Vec{r.door_x+.5,r.door_y+.5};
        assert(t.clear(westDoor)&&t.clear(eastDoor));
        assert(t.path(plaza,stop).size()&&t.path(stop,plaza).size());
        auto walk=[&](Vec goal){
            assert(w.go_to(goal));
            for(int i=0;i<2000&&distance(w.people()[0].pos,goal)>.19;i++){
                auto old=w.people()[0].pos;w.tick();
                auto now=w.people()[0].pos;
                assert(t.clear(now)&&distance(old,now)<=stats(Job::warrior,1).speed*World::step_seconds+.00001);
            }
            assert(distance(w.people()[0].pos,goal)<.25);
        };
        walk(stop);
        std::set<int> unique;
        for(auto [x,y]:r.seats){
            Vec goal{x+.5,y+.5};
            assert(unique.insert(y*FW+x).second);
            assert(t.path(stop,goal).size()&&t.path(goal,stop).size());
            walk(goal);
        }
        // Test both doors from the room and then return to the outside plaza.
        walk(westDoor);walk(stop);walk(eastDoor);walk(plaza);
        for(auto p:r.furnishing)for(int y=p.y;y<p.y+p.h;y++)for(int x=p.x;x<p.x+p.w;x++)
            assert(t.fine(x,y)==Tile::furniture&&!t.walkable(x,y));
        std::cout<<"room "<<r.id<<" real  "<<r.seats.size()<<" places visited, both thresholds and plaza return, all furniture solid.\n";
    }
    assert(facilities==2);
}
