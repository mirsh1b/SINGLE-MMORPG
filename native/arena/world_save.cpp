#include "world_adapter.hpp"
#include "../core/world.hpp"
#include <algorithm>
#include <charconv>
#include <cmath>
#include <iomanip>
#include <limits>
#include <locale>
#include <sstream>
namespace mmo::arena {
namespace {
template<class T>bool number(std::istream&in,T&v){
    std::string word;if(!(in>>word)||word.empty()||word.size()>32)return false;
    auto parsed=std::from_chars(word.data(),word.data()+word.size(),v);
    return parsed.ec==std::errc{}&&parsed.ptr==word.data()+word.size();
}
const Participant& member(const Match&m,SourceId key){return m.a.source==key?m.a:m.b;}
}
bool WorldAdapter::owns_source_space(InstanceId s,SourceId key)const{
    if(!s)return false;
    auto m=queue_.match_for(key);return m&&m->instance==s;
}
Actor WorldAdapter::projected_player(const World&w)const{
    auto a=w.people().front();
    auto space=w.combat_space(a);
    if(!space)return a;
    auto m=queue_.match_for(w.owner(a));
    if(!m||m->instance!=space)return a; // roster rejects invalid non-world coordinates
    const auto&p=member(*m,w.owner(a));
    if(p.ref!=w.combat_ref(a))return a;
    auto cap=stats(a);
    a.pos={p.return_pos.x_centi/100.,p.return_pos.y_centi/100.};
    a.hp=std::clamp(p.return_hp,1,cap.hp);a.energy=std::clamp(p.return_energy,0,cap.energy);
    a.way.clear();a.cursor=0;a.velocity={};a.swift_until=0;
    return a;
}
std::string WorldAdapter::player_checkpoint(const World&w)const{
    const auto&a=w.people().front();const auto space=w.combat_space(a);
    std::ostringstream out;out.imbue(std::locale::classic());
    out<<"SINGLE_ARENA_PLAYER 1 "<<space;
    if(space){
        auto r=w.combat_ref(a);
        out<<' '<<w.owner(a)<<' '<<r.id<<' '<<r.life<<' '<<std::setprecision(std::numeric_limits<double>::max_digits10)
           <<a.pos.x<<' '<<a.pos.y<<' '<<a.hp<<' '<<a.energy;
    }
    out<<'\n';return out.str();
}
bool WorldAdapter::restore_player(World&w,std::string_view blob)const{
    if(blob.empty()||blob.size()>256||w.people().empty())return false;
    std::istringstream in{std::string(blob)};in.imbue(std::locale::classic());
    std::string header;unsigned version=0;uint32_t space=0;
    if(!(in>>header)||header!="SINGLE_ARENA_PLAYER"||!number(in,version)||version!=1||!number(in,space))return false;
    if(!space){in>>std::ws;return in.eof();}
    auto&a=w.player();SourceId source=0;combat::Ref r{combat::Kind::player,0,0};Vec pos{};int hp=0,energy=0;
    if(!number(in,source)||source!=w.owner(a)||!number(in,r.id)||!number(in,r.life)||
       !owns_space(space,r)||!owns_source_space(space,source)||!number(in,pos.x)||!number(in,pos.y)||
       !std::isfinite(pos.x)||!std::isfinite(pos.y)||!arena::clear(pos)||
       !number(in,hp)||!number(in,energy))return false;
    in>>std::ws;if(!in.eof())return false;
    const auto cap=stats(a);
    if(hp<0||hp>cap.hp||energy<0||energy>cap.energy)return false;
    a.pos=pos;a.hp=hp;a.energy=energy;a.way.clear();a.cursor=0;a.velocity={};return true;
}
bool WorldAdapter::migrate_legacy_clock(const World&w){
    // Called only for a verified pre-arena save, after restore_shared.
    // Never reset a meaningful queue or Elo history.
    if(queue_.checkpoint()!=Queue{}.checkpoint()||!bookings_.empty()||!next_attempt_.empty()||!recent_.empty()||!recent_reports_.empty())return false;
    queue_.tick(w.tick_count(),{},0);
    return queue_.clock()==w.tick_count();
}
bool WorldAdapter::validate_restored(const World&w)const{
    if(queue_.clock()!=w.tick_count())return false;
    auto known=[&](SourceId key){return key>profile_base?bool(w.gear().inventory(key)):key>=2&&key<=w.people().size();};
    const auto*r=room(w);
    for(const auto&[key,b]:bookings_){
        if(!known(key)||!r)return false;
        if(b.waiting){
            bool seat=false;
            for(auto[x,y]:r->seats)if(distance(b.goal,{x+.5,y+.5})<.01){seat=true;break;}
            if(!seat)return false;
        }else if(b.retry){
            if(distance(b.goal,desk(*r))>.01)return false;
        }else if(!queue_.queued(key)||distance(b.goal,{})>.01)return false;
    }
    for(const auto&[key,t]:next_attempt_){(void)t;if(!known(key))return false;}
    for(const auto&[key,entry]:recent_){(void)entry;if(!known(key))return false;}
    for(const auto&[key,r]:recent_reports_)if(!known(key)||!known(r.a)||!known(r.b))return false;
    for(const auto&a:w.people()){
        auto s=w.combat_space(a);
        if(s&&(!owns_space(s,w.combat_ref(a))||!owns_source_space(s,w.owner(a))||!arena::clear(a.pos)))return false;
    }
    for(const auto& [id,m]:queue_.matches()){
        for(bool b:{false,true}){
            const auto&p=b?m.b:m.a;bool returned=b?m.b_returned:m.a_returned;
            if(returned)continue;
            const auto*a=find(w,p.source);
            if(!a||w.combat_ref(*a)!=p.ref)return false;
            const auto space=w.combat_space(*a);
            if(space&&space!=id)return false;
            if(m.phase==Phase::active&&space!=id)return false;
        }
    }
    return true;
}
}
