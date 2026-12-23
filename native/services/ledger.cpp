#include "ledger.hpp"
#include "../core/world.hpp"
#include <algorithm>
#include <cmath>
#include <limits>

namespace mmo::services {
namespace {
constexpr int limit=std::numeric_limits<int>::max();
bool at(Vec p,Vec q){return std::isfinite(p.x)&&std::isfinite(p.y)&&distance(p,q)<=service_reach;}
bool same(const Request&a,const Request&b){
    return a.serial==b.serial&&a.station==b.station&&a.amount==b.amount&&a.action==b.action;
}
bool inside(Vec p){return std::isfinite(p.x)&&std::isfinite(p.y)&&p.x>=0&&p.x<FW&&p.y>=0&&p.y<FH;}
bool valid_action(Action a){return int(a)<=int(Action::consume_food);}
int restore(int old,int cap,int rate,uint64_t pulses){
    if(old>=cap)return cap;
    const uint64_t need=uint64_t((int64_t(cap)-old+rate-1)/rate);
    return pulses>=need?cap:old+int(pulses)*rate;
}
}
bool Ledger::add_station(Station s){
    if(!s.id||!inside(s.position)||s.occupants||!s.seat_actors.empty()||s.stock<0||s.price<0||s.capacity<0||s.capacity>int(max_seats))return false;
    switch(s.kind){
        case Kind::vendor:
            if(!s.staff_id||s.price<=0||s.capacity!=0||!s.seats.empty())return false;
            break;
        case Kind::bank:
            if(!s.staff_id||s.price||s.stock||s.capacity||!s.seats.empty())return false;
            break;
        case Kind::rest:
            if(s.staff_id||s.price||s.stock||!s.capacity||s.seats.size()!=size_t(s.capacity))return false;
            for(size_t i=0;i<s.seats.size();++i){
                if(!inside(s.seats[i]))return false;
                for(size_t j=0;j<i;++j)if(distance(s.seats[i],s.seats[j])<2*seat_reach)return false;
            }
            s.seat_actors.assign(s.seats.size(),0);
            break;
        default:return false;
    }
    return stations_.emplace(s.id,s).second;
}
bool Ledger::set_open(uint32_t id,bool open){
    auto it=stations_.find(id);
    if(it==stations_.end())return false;
    it->second.open=open;
    if(!open&&it->second.kind==Kind::rest){
        for(auto&kv:accounts_)if(kv.second.rest_station==id)release(kv.second);
    }
    return true;
}
const Station* Ledger::station(uint32_t id)const{
    auto it=stations_.find(id);return it==stations_.end()?nullptr:&it->second;
}
Account Ledger::account(uint32_t id)const{
    auto it=accounts_.find(id);return it==accounts_.end()?Account{}:it->second;
}
uint64_t Ledger::next_serial(uint32_t id)const{
    auto n=account(id).last.serial;
    return n==UINT64_MAX?0:n+1;
}
Result Ledger::execute(Actor&a,Actor*staff,const Request&r,uint64_t tick,bool purchase_space){
    if(!a.id||a.gold<0)return {Code::invalid_actor};
    if(!r.serial||!valid_action(r.action))return {Code::stale};
    auto it=accounts_.find(a.id);
    if(it!=accounts_.end()&&r.serial==it->second.last.serial){
        return same(r,it->second.last)?Result{it->second.last_code,true}:Result{Code::stale};
    }
    if(r.serial!=next_serial(a.id))return {Code::stale};
    auto&v=accounts_[a.id];
    const auto code=apply(a,staff,v,r,tick,purchase_space);
    v.last=r;v.last_code=code;
    return {code};
}
Code Ledger::apply(Actor&a,Actor*staff,Account&v,const Request&r,uint64_t tick,bool purchase_space){
    if(r.amount<=0)return Code::invalid_amount;
    if(a.hp<=0||a.energy<0)return Code::invalid_actor;
    if(r.action==Action::consume_food){
        if(r.station||r.amount!=1)return Code::invalid_amount;
        if(!v.food)return Code::insufficient_stock;
        const auto cap=stats(a);
        if(a.hp>=cap.hp&&a.energy>=cap.energy)return Code::full;
        --v.food;
        a.hp=restore(a.hp,cap.hp,15,1);a.energy=restore(a.energy,cap.energy,20,1);
        return Code::ok;
    }
    if(r.action==Action::end_rest){
        if(r.amount!=1||r.station!=v.rest_station||!v.rest_station)return Code::not_resting;
        release(v);return Code::ok;
    }
    auto it=stations_.find(r.station);
    if(it==stations_.end()||!it->second.open)return Code::unavailable;
    auto&s=it->second;
    if(s.kind!=Kind::rest&&!at(a.pos,s.position))return Code::too_far;
    if(s.kind!=Kind::rest){
        if(!staff||staff==&a||staff->id==a.id||staff->id!=s.staff_id||staff->hp<=0||
           staff->gold<0||!at(staff->pos,s.position))return Code::invalid_staff;
    }
    switch(r.action){
        case Action::buy_food:{
            if(s.kind!=Kind::vendor)return Code::unavailable;
            if(r.amount>s.stock)return Code::insufficient_stock;
            if(r.amount>limit/s.price)return Code::overflow;
            const int cost=r.amount*s.price;
            if(cost>a.gold)return Code::insufficient_gold;
            if(staff->gold>limit-cost||v.food>limit-r.amount)return Code::overflow;
            if(!purchase_space)return Code::full;
            a.gold-=cost;staff->gold+=cost;s.stock-=r.amount;v.food+=r.amount;
            return Code::ok;
        }
        case Action::deposit:
            if(s.kind!=Kind::bank)return Code::unavailable;
            if(r.amount>a.gold)return Code::insufficient_gold;
            if(v.bank>limit-r.amount)return Code::overflow;
            a.gold-=r.amount;v.bank+=r.amount;return Code::ok;
        case Action::withdraw:
            if(s.kind!=Kind::bank)return Code::unavailable;
            if(r.amount>v.bank)return Code::insufficient_bank;
            if(a.gold>limit-r.amount)return Code::overflow;
            v.bank-=r.amount;a.gold+=r.amount;return Code::ok;
        case Action::begin_rest:{
            if(s.kind!=Kind::rest)return Code::unavailable;
            if(r.amount!=1)return Code::invalid_amount;
            if(v.rest_station)return Code::already_resting;
            if(s.occupants>=s.capacity)return Code::full;
            int seat=-1;double best=seat_reach;
            bool nearby=false;
            for(size_t i=0;i<s.seats.size();++i){
                double d=distance(a.pos,s.seats[i]);if(d<=seat_reach)nearby=true;
                if(d<=best&&!s.seat_actors[i]){seat=int(i);best=d;}
            }
            if(seat<0)return nearby?Code::full:Code::too_far;
            s.seat_actors[size_t(seat)]=a.id;
            ++s.occupants;v.rest_station=s.id;v.rest_seat=seat;v.last_rest_tick=tick;
            a.velocity={};
            return Code::ok;
        }
        default:return Code::unavailable;
    }
}
Result Ledger::consume_bag(Actor& a,const Request&r,uint64_t tick,int available){
    if(available<0||r.action!=Action::consume_food||accounts_[a.id].food)return {Code::unavailable};
    accounts_[a.id].food=available;auto out=execute(a,nullptr,r,tick);accounts_[a.id].food=0;return out;
}
int Ledger::extract_food(uint32_t id){
    auto it=accounts_.find(id);if(it==accounts_.end())return 0;
    int amount=it->second.food;it->second.food=0;return amount;
}
void Ledger::release(Account&v){
    if(v.rest_station){
        auto it=stations_.find(v.rest_station);
        if(it!=stations_.end()&&it->second.occupants>0&&v.rest_seat>=0&&size_t(v.rest_seat)<it->second.seat_actors.size()){
            it->second.seat_actors[size_t(v.rest_seat)]=0;
            --it->second.occupants;
        }
    }
    v.rest_station=0;v.rest_seat=-1;v.last_rest_tick=0;
}
void Ledger::stop_rest(Actor&a){
    auto it=accounts_.find(a.id);
    if(it!=accounts_.end())release(it->second);
}
bool Ledger::advance_rest(Actor&a,uint64_t tick){
    auto it=accounts_.find(a.id);
    if(it==accounts_.end()||!it->second.rest_station)return false;
    auto&v=it->second;auto*s=station(v.rest_station);
    if(!s||!s->open||a.hp<=0||v.rest_seat<0||size_t(v.rest_seat)>=s->seats.size()||
       !inside(a.pos)||distance(a.pos,s->seats[size_t(v.rest_seat)])>seat_reach||
       a.energy<0||!std::isfinite(a.velocity.x)||!std::isfinite(a.velocity.y)||distance(a.velocity,{})>.01){release(v);return false;}
    if(tick<v.last_rest_tick)return true;
    const uint64_t pulses=(tick-v.last_rest_tick)/10;
    if(pulses){
        v.last_rest_tick+=pulses*10;
        auto cap=stats(a);
        a.hp=restore(a.hp,cap.hp,2,pulses);
        a.energy=restore(a.energy,cap.energy,3,pulses);
    }
    return true;
}
} // namespace mmo::services
