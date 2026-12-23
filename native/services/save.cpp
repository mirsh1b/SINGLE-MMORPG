#include "save.hpp"
#include "../core/world.hpp"
#include <algorithm>
#include <charconv>
#include <cmath>
#include <locale>
#include <set>
#include <sstream>
#include <type_traits>
#include <unordered_map>

namespace mmo::services {
namespace {
class Reader {
    std::istringstream input;
public:
    explicit Reader(std::string_view s):input(std::string(s)){input.imbue(std::locale::classic());}
    bool word(std::string_view expected){
        std::string s;return bool(input>>s)&&s==expected;
    }
    template<class T>bool number(T&value){
        static_assert(std::is_integral<T>::value);
        std::string s;if(!(input>>s)||s.empty()||s.size()>24)return false;
        T v{};const auto r=std::from_chars(s.data(),s.data()+s.size(),v);
        if(r.ec!=std::errc{}||r.ptr!=s.data()+s.size())return false;
        value=v;return true;
    }
    bool done(){input>>std::ws;return input.eof();}
};
struct Wallet {size_t index;int gold,hp,energy;};
constexpr size_t max_actors=2000,max_stations=4096,max_bytes=2*1024*1024;
bool valid_actor(const Actor&a,int gold,int hp,int energy){
    auto s=stats(a.job,a.level);
    return a.id&&gold>=0&&hp>=0&&hp<=s.hp&&energy>=0&&energy<=s.energy;
}
}
std::string encode(const Ledger&l,const std::vector<Actor>&actors,uint64_t tick){
    std::ostringstream out;out.imbue(std::locale::classic());
    out<<"SINGLE_SERVICES 1\nTICK "<<tick<<"\nACTORS "<<actors.size()<<'\n';
    for(const auto&a:actors){
        Account v=l.account(a.id);
        const uint64_t phase=tick>=v.last_rest_tick?std::min(uint64_t(9),tick-v.last_rest_tick):0;
        out<<a.id<<' '<<a.gold<<' '<<a.hp<<' '<<a.energy<<' '<<v.food<<' '<<v.bank<<' '
           <<v.last.serial<<' '<<int(v.last.action)<<' '<<v.last.station<<' '<<v.last.amount<<' '
           <<int(v.last_code)<<' '<<v.rest_station<<' '<<v.rest_seat<<' '<<(v.rest_station?phase:0)<<'\n';
    }
    out<<"STATIONS "<<l.stations_.size()<<'\n';
    for(const auto&[id,s]:l.stations_)out<<id<<' '<<int(s.kind)<<' '<<s.stock<<' '<<int(s.open)<<'\n';
    out<<"END\n";return out.str();
}
bool decode(std::string_view blob,Ledger&ledger,std::vector<Actor>&actors,uint64_t now){
    if(blob.empty())return true; // legacy: load on new/default world
    if(blob.size()>max_bytes||actors.empty()||actors.size()>max_actors||ledger.stations_.size()>max_stations)return false;
    Reader r(blob);unsigned version=0;uint64_t saved_tick=0;size_t count=0;
    if(!r.word("SINGLE_SERVICES")||!r.number(version)||version!=1||
       !r.word("TICK")||!r.number(saved_tick)||!r.word("ACTORS")||
       !r.number(count)||count==0||count>actors.size())return false;

    std::unordered_map<uint32_t,size_t> indices;
    for(size_t i=0;i<actors.size();++i)if(!actors[i].id||!indices.emplace(actors[i].id,i).second)return false;
    Ledger next=ledger;next.accounts_.clear();
    for(auto&kv:next.stations_){
        kv.second.occupants=0;
        std::fill(kv.second.seat_actors.begin(),kv.second.seat_actors.end(),0);
    }
    std::vector<Wallet> wallets;wallets.reserve(count);
    std::set<uint32_t> seen;
    for(size_t i=0;i<count;++i){
        uint32_t id=0;int gold=0,hp=0,energy=0,action=0,code=0;uint64_t phase=0;
        Account v;
        if(!r.number(id)||!r.number(gold)||!r.number(hp)||!r.number(energy)||!r.number(v.food)||!r.number(v.bank)||
           !r.number(v.last.serial)||!r.number(action)||!r.number(v.last.station)||!r.number(v.last.amount)||
           !r.number(code)||!r.number(v.rest_station)||!r.number(v.rest_seat)||!r.number(phase))return false;
        auto at=indices.find(id);
        if(at==indices.end()||!seen.insert(id).second||
           !valid_actor(actors[at->second],gold,hp,energy)||v.food<0||v.bank<0||
           action<0||action>int(Action::consume_food)||code<0||code>int(Code::invalid_actor)||
           (!v.rest_station&&(v.rest_seat!=-1||phase))||
           (v.rest_station&&(v.rest_seat<0||phase>9||phase>saved_tick)))return false;
        v.last.action=Action(action);v.last_code=Code(code);
        if(!v.last.serial&&(v.last.station||v.last.amount||v.last.action!=Action::buy_food||v.last_code!=Code::unavailable))return false;
        // Station geometry may move between game versions. Old seats are released
        // rather than teleporting actors/new occupants on restore.
        v.last_rest_tick=now-std::min(now,phase);
        next.accounts_.emplace(id,v);
        wallets.push_back({at->second,gold,hp,energy});
    }
    size_t station_count=0;seen.clear();
    if(!r.word("STATIONS")||!r.number(station_count)||station_count>next.stations_.size())return false;
    for(size_t i=0;i<station_count;++i){
        uint32_t id=0;int kind=0,stock=0,open=0;
        if(!r.number(id)||!r.number(kind)||!r.number(stock)||!r.number(open))return false;
        auto it=next.stations_.find(id);
        if(it==next.stations_.end()||!seen.insert(id).second||kind!=int(it->second.kind)||
           stock<0||(it->second.kind!=Kind::vendor&&stock)||(open!=0&&open!=1))return false;
        it->second.stock=stock;it->second.open=open!=0;
    }
    if(!r.word("END")||!r.done())return false;

    for(const auto&w:wallets){
        const auto&a=actors[w.index];auto&v=next.accounts_.at(a.id);
        if(!v.rest_station)continue;
        auto it=next.stations_.find(v.rest_station);
        bool valid=false;
        if(it!=next.stations_.end()&&it->second.kind==Kind::rest&&it->second.open&&w.hp>0){
            auto&s=it->second;size_t seat=static_cast<size_t>(v.rest_seat);
            if(seat<s.seats.size()&&std::isfinite(a.pos.x)&&std::isfinite(a.pos.y)&&
               distance(a.pos,s.seats[seat])<=seat_reach&&distance(a.velocity,{})<=.01&&
               !s.seat_actors[seat]&&s.occupants<s.capacity){
                valid=true;++s.occupants;s.seat_actors[seat]=a.id;
            }
        }
        if(!valid){v.rest_station=0;v.rest_seat=-1;v.last_rest_tick=0;}
    }
    for(const auto&w:wallets){auto&a=actors[w.index];a.gold=w.gold;a.hp=w.hp;a.energy=w.energy;}
    ledger=std::move(next);return true;
}
}
