#include "../native/core/world.hpp"
#include <cassert>
#include <iostream>
using namespace mmo;
int main(){
    World w(8);
    auto stations=w.staff_stations();assert(stations.size()==2);
    assert(stations[0].id==1001&&stations[1].id==1003);
    const auto& terrain=w.terrain();
    for(auto s:stations){
        assert(terrain.clear(s.staff)&&terrain.clear(s.customer));
        assert(distance(s.staff,s.customer)<=2.0);
        const auto& room=terrain.interiors();
        bool found=false;for(auto&r:room)if(r.id==s.room_id){
            assert(r.contains(s.staff.x,s.staff.y)&&r.contains(s.customer.x,s.customer.y));
            assert(!terrain.path(local(105,96),s.staff).empty());
            assert(!terrain.path(s.staff,local(105,96)).empty());found=true;
        }
        assert(found);
    }
    assert(w.people().size()==9&&!w.station_open(1001)&&!w.station_open(1003));
    bool walked[2]{},arrived[2]{};
    auto advance=[&](){
        Vec old[]={w.people()[1].pos,w.people()[2].pos};
        w.tick();
        for(int i=0;i<2;++i){
            const auto& a=w.people()[i+1];
            assert(terrain.clear(a.pos));
            double d=distance(a.pos,old[i]);
            assert(d<.91);
            walked[i]|=d>.01;
            arrived[i]|=w.staff_present(stations[i].id);
        }
    };
    for(int i=0;i<1200;++i)advance();
    assert(walked[0]&&walked[1]&&arrived[0]&&arrived[1]);
    // 08:20, both real employees have walked to their posts; only tavern is open.
    assert(w.staff_present(1001)&&w.staff_present(1003));
    assert(w.station_open(1001)&&!w.station_open(1003));
    while(w.tick_count()<3600)advance();
    assert(w.station_open(1001)&&w.station_open(1003)); // 09:00
    while(w.tick_count()<36000)advance();
    assert(w.station_open(1001)&&!w.station_open(1003)); // 18:00
    assert(w.people()[2].work_station==0);
    while(w.tick_count()<54000)advance();
    assert(!w.station_open(1001)&&!w.station_open(1003)); // 23:00
    assert(w.people()[1].work_station==0);
    int independent=0;for(size_t i=3;i<w.people().size();i++)independent+=w.people()[i].actions>0;
    assert(independent>0);
    std::cout<<"STAFF: actor 2 and 3 walked to physical posts at shift preparation; 08 tavern only, 09 both, 18 bank closed, 23 both closed. "
             <<independent<<" other NPCs independently acted. No position jump.\n";
}
