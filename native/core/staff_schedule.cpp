#include "world.hpp"
#include <algorithm>
namespace mmo {
std::vector<StaffStation> World::staff_stations()const{
    std::vector<StaffStation> result;
    for(const auto& r:terrain_.interiors()){
        if(r.id==1&&r.type==Facility::tavern)
            result.push_back({1001,r.id,2,{r.x+10.5,r.y+3.5},{r.x+10.5,r.y+4.5},8,8,23});
        if(r.id==2&&r.type==Facility::bank)
            result.push_back({1003,r.id,3,{r.x+12.5,r.y+6.5},{r.x+12.5,r.y+8.5},8,9,18});
        if(r.id==4&&r.type==Facility::auction)
            result.push_back({1004,r.id,4,{r.x+12.5,r.y+1.5},{r.x+12.5,r.y+4.5},8,8,23});
    }
    std::sort(result.begin(),result.end(),[](const auto& a,const auto& b){return a.id<b.id;});
    return result;
}
bool World::staff_present(uint32_t id)const{
    for(const auto& s:staff_stations())if(s.id==id){
        for(const auto& a:people_)if(a.id==s.actor_id)
            return a.work_station==int(id)&&distance(a.pos,s.staff)<.25&&distance(a.velocity,{})<.05;
    }
    return false;
}
bool World::station_open(uint32_t id)const{
    for(const auto& s:staff_stations())if(s.id==id)
        return s.within_hours(time_)&&staff_present(id);
    return false;
}
bool World::work_shift(Actor& a){
    // Other autonomous citizens incur no station lookup or pathfinding work.
    if(a.id!=2&&a.id!=3&&a.id!=4)return false;
    for(const auto& s:staff_stations()){
        if(s.actor_id!=a.id)continue;
        if(!s.on_duty(time_)){
            if(a.work_station==int(s.id)){
                a.work_station=0;a.way.clear();a.cursor=0;
                a.target=-1;a.next_plan=time_;a.velocity={};
            }
            return false;
        }
        if(a.work_station!=int(s.id)){
            ledger_.stop_rest(a);a.work_station=int(s.id);a.work_retry=0;
            a.way.clear();a.cursor=0;a.target=-1;
            a.visiting_room=false;a.room_seat=-1;a.leave_room_at=0;
        }
        if(distance(a.pos,s.staff)<.17){
            a.way.clear();a.cursor=0;a.velocity={};a.intent=Intent::idle;
            return true;
        }
        if(a.cursor>=a.way.size()){
            if(time_<a.work_retry){a.velocity={};a.intent=Intent::idle;return true;}
            a.way=terrain_.path(a.pos,s.staff);a.cursor=0;
            if(a.way.empty()){a.work_retry=time_+50;a.velocity={};return true;}
        }
        follow(a);a.intent=Intent::travel;return true;
    }
    return false;
}
}
