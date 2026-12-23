#include "world_adapter.hpp"
#include "../core/world.hpp"
#include "../combat/personality.hpp"
#include <algorithm>
namespace mmo::arena {
bool WorldAdapter::route(World&w,Actor&a,Vec goal){
    auto path=w.combat_path(0,a.pos,goal);
    if(path.empty()&&distance(a.pos,goal)>.12)return false;
    a.way=std::move(path);a.cursor=0;a.target=-1;a.visiting_room=false;
    a.room_seat=-1;a.leave_room_at=0;a.intent=Intent::travel;return true;
}
bool WorldAdapter::npc_lobby_busy(const World&w,const Actor&a)const{
    const auto key=w.owner(a);
    return a.id>1&&w.combat_space(a)==0&&(bookings_.count(key)||queue_.queued(key).has_value());
}
bool WorldAdapter::npc_lobby_step(World&w,Actor&a){
    if(a.id<=3||w.combat_space(a)!=0)return false; // actual staff shifts are never sacrificed
    const auto key=w.owner(a);const auto now=w.tick_count();auto*r=room(w);
    if(!r)return false;
    if(!available(w,a)){
        if(bookings_.erase(key)){next_attempt_[key]=now+300;queue_.cancel(key,now);}
        return false;
    }
    auto it=bookings_.find(key);
    auto ticket=queue_.queued(key);
    if(ticket){
        // Recreate a voluntary wait itinerary after a save/restart.
        if(it==bookings_.end())it=bookings_.emplace(key,Booking{false,{},0}).first;
        auto&b=it->second;
        if(!r->contains(a.pos.x,a.pos.y)){cancel(w,a);return false;}
        if(!b.waiting){
            for(size_t offset=0;offset<r->seats.size();++offset){
                auto[x,y]=r->seats[(size_t(a.id)+offset)%r->seats.size()];
                Vec seat{x+.5,y+.5};
                bool used=std::any_of(bookings_.begin(),bookings_.end(),[&](auto&entry){
                    return entry.first!=key&&entry.second.waiting&&distance(entry.second.goal,seat)<.1;});
                if(!used&&route(w,a,seat)){b.waiting=true;b.goal=seat;break;}
            }
            if(!b.waiting){a.way.clear();a.cursor=0;a.velocity={};return true;}
        }
        if(a.cursor<a.way.size())w.follow(a);
        else{a.velocity={};a.intent=Intent::idle;}
        return true;
    }
    if(it!=bookings_.end()){
        auto&b=it->second;
        if(b.waiting||now>=b.retry){bookings_.erase(it);a.way.clear();a.cursor=0;next_attempt_[key]=now+600;return false;}
        if(eligible(w,a,true)){
            if(enqueue(w,a,true)==EnqueueCode::queued){a.way.clear();a.cursor=0;a.velocity={};return true;}
            bookings_.erase(it);next_attempt_[key]=now+300;return false;
        }
        if(a.cursor>=a.way.size()&&!route(w,a,desk(*r))){bookings_.erase(it);next_attempt_[key]=now+300;return false;}
        w.follow(a);return true;
    }
    // A personal leisure decision; never override a real work/commerce trip,
    // a current battle, an overcrowded lobby or an exhausted actor.
    if(a.visiting_room||a.target>=0||a.cursor<a.way.size()||a.goods>=12||
       now<next_attempt_[key]||distance(a.pos,desk(*r))>120)return false;
    next_attempt_[key]=now+100+a.id%61;
    auto p=combat::ai::personality(w.seed(),a.id);
    auto st=stats(a);
    if(p.bravery<=55||a.hp*100<st.hp*(combat::ai::retreat_hp_percent(p)+20)||
        a.energy*100<st.energy*(combat::ai::recover_energy_percent(p)+15)||
        mix(uint32_t(p.key)^uint32_t(now/100))%100>=uint32_t(p.bravery-40))return false;
    if(bookings_.size()>=r->seats.size())return false;
    if(!route(w,a,desk(*r)))return false;
    bookings_.emplace(key,Booking{false,desk(*r),now+900});
    w.follow(a);return true;
}
}
