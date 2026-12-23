#include "world.hpp"
#include "../combat/personality.hpp"

namespace mmo {
bool World::visit_room(Actor& a) {
    if(a.visiting_room){
        if(a.cursor<a.way.size()){
            follow(a);a.intent=Intent::travel;return true;
        }
        a.velocity={};
        if(!a.leave_room_at){
            if(!service(a,1002,services::Action::begin_rest,1,ledger_.next_serial(a.id))){
                a.visiting_room=false;a.room_seat=-1;a.next_room_visit=time_+200;return false;
            }
            a.leave_room_at=time_+20+(mix(seed_+a.id)%30);
        }
        ledger_.advance_rest(a,time_);
        if(time_<a.leave_room_at){
            a.intent=Intent::idle;
            return true;
        }
        ledger_.stop_rest(a);a.visiting_room=false;a.leave_room_at=0;a.room_seat=-1;
        a.next_room_visit=time_+1200+mix(seed_+a.id*1531)%1800;
        return false;
    }
    // A native, deterministic discretionary stop, not an economic reward.
    // Nearby residents choose whether to visit while they are available.
    if(a.target>=0||time_<a.next_plan||time_<a.next_room_visit||
       a.goods>=5||a.energy<15||a.hp<stats(a.job,a.level).hp/2)return false;
    const auto traits=combat::ai::personality(seed_,a.id);
    for(const auto& room:terrain_.interiors()){
        if(room.type!=Facility::tavern)continue;
        Vec entry{room.door_x+.5,room.door_y+1.5};
        if(distance(a.pos,entry)>38||room.contains(a.pos.x,a.pos.y))continue;
        int neighbours=0;for(const auto& other:people_)
            if(other.id!=a.id&&distance(other.pos,a.pos)<16)++neighbours;
        if(!combat::ai::prefers_tavern(traits,time_,100*a.energy/stats(a.job,a.level).energy,neighbours))return false;
        // Reserve a distinct reachable seat for each active visit; the
        // physical grid is authoritative, not the presentation chairs.
        int seat=-1;
        for(size_t n=0;n<room.seats.size();n++){
            size_t i=(n+mix(seed_+a.id))%room.seats.size();
            bool taken=false;const auto* seating=ledger_.station(1002);
            if(seating&&i<seating->seat_actors.size()&&seating->seat_actors[i])taken=true;
            for(const auto& resident:people_)if(resident.id!=a.id&&resident.room_seat==int(i))taken=true;
            if(!taken){seat=int(i);break;}
        }
        if(seat<0)continue;
        auto [sx,sy]=room.seats[seat];
        Vec stop{sx+.5,sy+.5};
        auto path=terrain_.path(a.pos,stop);
        if(path.empty())continue;
        a.way=std::move(path);a.cursor=0;a.visiting_room=true;a.room_seat=seat;
        a.intent=Intent::travel;return true;
    }
    return false;
}
}
