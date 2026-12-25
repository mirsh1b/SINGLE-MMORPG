#include "world.hpp"
#include "../combat/personality.hpp"
#include "../characters/residents.hpp"

namespace mmo {
// Use ordinary routes and the existing checkpointed plan timer. A stroll
// offers no items, XP, free healing or immunity to attacks.
bool World::leisure_walk(Actor& a,bool needs_recovery){
    const auto plan=characters::leveling_routine(a.id);
    if(needs_recovery||!plan.on_break(time_)){
        if(a.intent==Intent::stroll){
            a.way.clear();a.cursor=0;a.velocity={};a.intent=Intent::idle;
            a.next_plan=time_;
        }
        return false;
    }
    if(a.intent==Intent::stroll&&a.cursor<a.way.size()){
        follow(a);return true;
    }
    a.velocity={};
    if(time_<a.next_plan)return true;
    const auto key=mix(seed_^a.id*1531u^uint32_t(time_));
    if(a.intent==Intent::stroll){
        a.intent=Intent::idle;a.way.clear();a.cursor=0;
        a.next_plan=time_+18+(100-plan.pace)/3+key%40;return true;
    }
    // Disperse around the nearest town square rather than piling up at
    // a service counter. No site reservation or resource interaction.
    Vec center=a.pos;double best=1e9;
    for(const auto& site:terrain_.landmarks())if(site.kind==SiteKind::town){
        Vec p=local(site.x,site.y);double d=distance(p,a.pos);
        if(d<best){best=d;center=p;}
    }
    for(unsigned i=0;i<5;i++){
        const auto k=mix(key+i);
        Vec stop=center+Vec{double(int(k%43)-21),double(int((k/43)%31)-15)};
        if(distance(a.pos,stop)<4||!terrain_.clear(stop))continue;
        auto path=terrain_.path(a.pos,stop);
        if(path.empty())continue;
        a.way=std::move(path);a.cursor=0;a.intent=Intent::stroll;
        follow(a);return true;
    }
    a.intent=Intent::idle;a.next_plan=time_+30+key%50;return true;
}

bool World::visit_room(Actor& a) {
    const auto plan=characters::leveling_routine(a.id);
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
            if(plan.on_break(time_))a.leave_room_at+=2*(100-plan.pace);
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
    if(a.target>=0||a.intent==Intent::stroll||time_<a.next_plan||time_<a.next_room_visit||
       material_count(a)>=5||a.energy<15||a.hp<stats(a).hp/2)return false;
    const auto traits=combat::ai::personality(seed_,a.id);
    for(const auto& room:terrain_.interiors()){
        if(room.type!=Facility::tavern)continue;
        Vec entry{room.door_x+.5,room.door_y+1.5};
        if(distance(a.pos,entry)>38||room.contains(a.pos.x,a.pos.y))continue;
        int neighbours=0;for(const auto& other:people_)
            if(other.id!=a.id&&distance(other.pos,a.pos)<16)++neighbours;
        if(!plan.on_break(time_)&&plan.pace>=80)return false;
        if(!combat::ai::prefers_tavern(traits,time_,100*a.energy/stats(a).energy,neighbours))return false;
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
