#include "../combat/classes.hpp"
#include "../combat/ai.hpp"
#include "world.hpp"
#include "layout_migration.hpp"
#include <memory>
#include <algorithm>
#include <charconv>
#include <cmath>
#include <iomanip>
#include <limits>
#include <locale>
#include <set>
#include <sstream>
#include <type_traits>

namespace mmo {
namespace {
constexpr size_t max_bytes=64*1024*1024, max_actors=1999, max_creatures=100000;
constexpr size_t max_route=65536, max_route_total=1000000, max_route_checks=16000000;
constexpr uint64_t max_tick=std::numeric_limits<uint64_t>::max()-1000000;

// No stream unsigned coercion or permissive partial parsing. All values
// are locale-independent, finite, bounded, and consume their entire token.
class Reader {
    std::string_view rest_;
    static bool space(char c){return c==' '||c=='\t'||c=='\r'||c=='\n';}
    std::string_view next(){
        while(!rest_.empty()&&space(rest_.front()))rest_.remove_prefix(1);
        size_t n=0;while(n<rest_.size()&&!space(rest_[n]))++n;
        auto token=rest_.substr(0,n);rest_.remove_prefix(n);return token;
    }
public:
    explicit Reader(std::string_view s):rest_(s){}
    bool word(std::string_view expected){return next()==expected;}
    template<class T>bool number(T&value){
        static_assert(std::is_arithmetic_v<T>&&!std::is_same_v<T,bool>);
        auto token=next();
        if(token.empty()||token.size()>32)return false;
        T v{};const char* end=token.data()+token.size();
        const auto result=std::from_chars(token.data(),end,v);
        if(result.ec!=std::errc{}||result.ptr!=end)return false;
        if constexpr(std::is_floating_point_v<T>)if(!std::isfinite(v))return false;
        value=v;return true;
    }
    bool flag(bool&v){int n;if(!number(n)||n<0||n>1)return false;v=(n!=0);return true;}
    bool vec(Vec&v){return number(v.x)&&number(v.y);}
    bool done(){return next().empty();}
};

void write_vec(std::ostream& out,Vec v){out<<v.x<<' '<<v.y<<' ';}
bool physical(const Terrain&t,Vec p){
    return std::isfinite(p.x)&&std::isfinite(p.y)&&p.x>=0&&p.x<FW&&p.y>=0&&p.y<FH&&t.clear(p);
}
// Serialized paths include the cursor and already-consumed prefix because the
// complete path participates in planning/technique state. Validate every
// endpoint and the unconsumed walkable segments; no teleport/rebuild on load.
bool valid_remaining_route(const World&w,const Terrain& layout,uint32_t space,const Actor&a,size_t&checks){
    Vec prior=a.pos;
    for(size_t i=a.cursor;i<a.way.size();i++){
        const auto next=a.way[i];const auto diff=next-prior;
        const double len=distance(diff,{});
        size_t n=size_t(std::ceil(len*2));
        if(n>max_route_checks-checks)return false;
        checks+=n;
        for(size_t j=1;j<=n;j++)
            if(!(space?w.combat_clear(space,prior+diff*(double(j)/n)):layout.clear(prior+diff*(double(j)/n))))return false;
        prior=next;
    }
    return true;
}
bool schedule(const Actor&a){
    return a.next_plan<=max_tick&&a.next_action<=max_tick&&a.swift_until<=max_tick&&
           a.ready_at<=max_tick&&a.next_room_visit<=max_tick&&a.leave_room_at<=max_tick&&a.work_retry<=max_tick;
}
bool read_actor(Reader&r,const World&w,unsigned version,const Actor&identity,Actor& a,size_t&points,size_t&checks,
                const std::vector<StaffStation>& stations,const Terrain& t,uint32_t& parsed_space){
    uint32_t space=0;
    a.equipment=identity.equipment;
    int job=0,intent=0;size_t count=0;
    if(!r.word("NPC")||!r.number(a.id)||a.id!=identity.id||!r.number(job)||job<0||job>int(Job::greatsword)||
       (version>=3&&(!r.number(space)||(space&&!w.arena_owner_space(space,w.owner(identity)))))||
       !r.vec(a.pos)||!(space?w.combat_clear(space,a.pos):physical(t,a.pos))||!r.vec(a.velocity)||distance(a.velocity,{})>20.0||
       !r.number(a.direction)||a.direction<0||a.direction>3||
       !r.number(a.level)||a.level<1||a.level>combat::max_character_level||
       !r.number(a.xp)||a.xp<0||(a.level==100?a.xp>=6000:a.xp>=combat::xp_to_next(a.level))||
       !r.number(a.hp)||!r.number(a.energy)||!r.number(a.gold)||a.gold<0||
       !r.number(a.goods)||a.goods<0||a.goods>12||
       !r.number(a.actions)||a.actions<0||
       !r.number(intent)||intent<0||intent>int(Intent::stroll)||
       !r.number(a.next_plan)||!r.number(a.next_action)||!r.number(a.swift_until)||!r.number(a.ready_at)||
       !r.number(a.next_room_visit)||!r.number(a.leave_room_at)||
       !r.flag(a.visiting_room)||!r.number(a.room_seat)||
       !r.number(a.work_station)||a.work_station<0||!r.number(a.work_retry)||!schedule(a)||
       !r.number(a.target)||a.target<-1||a.target>=int(t.landmarks().size())||
       !r.number(a.cursor)||!r.number(count)||count>max_route||count>max_route_total-points||a.cursor>count)
        return false;
    if(a.level==100)a.xp=0; // normalize accepted legacy capped profiles
    // Owned NPC gear was restored before shared records. A mismatched job
    // cannot silently acquire another class or use its equipment.
    if(auto* inv=w.gear().inventory(w.owner(identity));inv&&inv->job!=job)return false;
    a.job=Job(job);a.intent=Intent(intent);
    auto limits=stats(a);
    if(a.hp<0||a.hp>limits.hp||a.energy<0||a.energy>limits.energy)return false;
    if(space&&(a.visiting_room||a.work_station||a.target!=-1))return false;
    if(a.visiting_room){
        const auto& rooms=t.interiors();
        auto tavern=std::find_if(rooms.begin(),rooms.end(),[](const Interior& room){return room.type==Facility::tavern;});
        if(tavern==rooms.end()||a.room_seat<0||size_t(a.room_seat)>=tavern->seats.size())return false;
    }else if(a.room_seat!=-1||a.leave_room_at!=0)return false;
    if(a.work_station){
        auto station=std::find_if(stations.begin(),stations.end(),[&](const StaffStation& s){
            return s.id==uint32_t(a.work_station)&&s.actor_id==a.id;
        });
        if(station==stations.end()||a.visiting_room||a.target!=-1)return false;
    }
    a.way.reserve(count);
    for(size_t j=0;j<count;j++){
        Vec p;if(!r.vec(p)||!(space?w.combat_clear(space,p):physical(t,p)))return false;a.way.push_back(p);
    }
    points+=count;
    parsed_space=space;return valid_remaining_route(w,t,space,a,checks);
}
bool migrate_actor_layout(const World&w,const Terrain& old,Actor&a,uint32_t space,size_t& checks){
    if(space)return true; // actual arena geometry did not change
    const auto& now=w.terrain();Vec prior=a.pos;
    if(!repair_layout_point(old,now,a.pos))return false;
    bool moved=distance(prior,a.pos)>1e-8;
    if(moved)a.velocity={};
    bool consumed_valid=true,residual_valid=true;
    for(size_t i=0;i<a.way.size();++i)if(!now.clear(a.way[i])){
        if(i<a.cursor)consumed_valid=false;else residual_valid=false;
    }
    if(!moved&&residual_valid&&valid_remaining_route(w,now,space,a,checks)){
        if(!consumed_valid){a.way.erase(a.way.begin(),a.way.begin()+a.cursor);a.cursor=0;}
        return true;
    }
    if(a.cursor>=a.way.size()){a.way.clear();a.cursor=0;return true;}
    Vec destination=a.way.back();
    if(!repair_layout_point(old,now,destination))return false;
    auto replacement=now.path(a.pos,destination);
    if(replacement.empty()||replacement.size()>max_route)return false;
    a.way=std::move(replacement);a.cursor=0;a.velocity={};
    return valid_remaining_route(w,now,space,a,checks);
}
void write_actor(std::ostream&out,const Actor&a,uint32_t space){
    out<<"NPC "<<a.id<<' '<<int(a.job)<<' '<<space<<' ';write_vec(out,a.pos);write_vec(out,a.velocity);
    out<<a.direction<<' '<<a.level<<' '<<a.xp<<' '<<a.hp<<' '<<a.energy<<' '<<a.gold<<' '
       <<a.goods<<' '<<a.actions<<' '<<int(a.intent)<<' '
       <<a.next_plan<<' '<<a.next_action<<' '<<a.swift_until<<' '<<a.ready_at<<' '
       <<a.next_room_visit<<' '<<a.leave_room_at<<' '<<int(a.visiting_room)<<' '<<a.room_seat<<' '
       <<a.work_station<<' '<<a.work_retry<<' '<<a.target<<' '<<a.cursor<<' '<<a.way.size()<<' ';
    for(auto p:a.way)write_vec(out,p);
    out<<'\n';
}
bool creature_cell(const Terrain&t,const creatures::Den& d,Vec p){
    if(!physical(t,p)||distance(p,{d.x+.5,d.y+.5})>d.leash+.001)return false;
    int x=int(p.x),y=int(p.y);
    return int(t.fine(x,y))<=int(Tile::ash)&&
           growth_zone(t.region(x/SCALE,y/SCALE),x/SCALE,y/SCALE)==d.zone;
}
bool read_creature(Reader&r,const Terrain&t,const creatures::Population&population,
                   const creatures::Creature&identity,creatures::Creature&c,unsigned version){
    if(!r.word("FOE")||!r.number(c.id)||c.id!=identity.id||
       !r.number(c.kind)||c.kind!=identity.kind||!r.number(c.den)||c.den!=identity.den||
       c.den<0||size_t(c.den)>=population.dens().size()||
       !r.number(c.level)||!r.number(c.facing)||(c.facing!=-1&&c.facing!=1)||
       !r.vec(c.home)||c.home.x!=identity.home.x||c.home.y!=identity.home.y||
       !r.vec(c.pos)||!r.vec(c.goal)||!r.number(c.next)||c.next>max_tick||
       !r.number(c.moves)||!r.flag(c.walking))return false;
    const auto& d=population.dens()[c.den];
    if(c.level<d.low||c.level>d.high||!creature_cell(t,d,c.home))return false;
    bool valid=false;
    if(version==1)valid=creature_cell(t,d,c.pos)&&creature_cell(t,d,c.goal);
    else{
        const auto&m=combat::ai::profile(c.kind);
        double leash=std::min(m.leash_cap,d.leash*100+m.leash_bonus)/100.;
        auto in_leash=[&](Vec p){return physical(t,p)&&distance(p,{d.x+.5,d.y+.5})<=leash+.001;};
        valid=in_leash(c.pos)&&in_leash(c.goal);
    }
    if(!valid)return false;
    if(c.walking)return distance(c.pos,c.goal)<(version==1?1.001:1.502);
    return c.pos.x==c.goal.x&&c.pos.y==c.goal.y;
}
void write_creature(std::ostream&out,const creatures::Creature&c){
    out<<"FOE "<<c.id<<' '<<c.kind<<' '<<c.den<<' '<<c.level<<' '<<c.facing<<' ';
    write_vec(out,c.home);write_vec(out,c.pos);write_vec(out,c.goal);
    out<<c.next<<' '<<c.moves<<' '<<int(c.walking)<<'\n';
}
}
std::string World::shared_checkpoint()const{
    std::ostringstream out;out.imbue(std::locale::classic());
    out<<std::setprecision(std::numeric_limits<double>::max_digits10);
    // Format version is independent of the roster and S001 ledger versions.
    out<<"SINGLE_SHARED "<<(terrain_.starter_layout()?4:3)<<"\nSEED "<<seed_<<"\nTICK "<<time_<<"\nNPCS "<<people_.size()-1<<'\n';
    for(size_t i=1;i<people_.size();i++)write_actor(out,people_[i],combat_space(people_[i]));
    out<<"FOES "<<wildlife_.living().size()<<'\n';
    for(const auto&c:wildlife_.living())write_creature(out,c);
    out<<"END\n";
    return out.str();
}
bool World::restore_shared(std::string_view blob,bool expand_legacy_eight){
    if(blob.empty()||blob.size()>max_bytes||people_.empty()||people_.size()-1>max_actors||
       wildlife_.living().size()>max_creatures)return false;
    Reader r(blob);unsigned version=0;uint32_t seed=0;uint64_t tick=0;size_t npc_count=0,foe_count=0;
    if(!r.word("SINGLE_SHARED")||!r.number(version)||(version!=1&&version!=2&&version!=3&&version!=4)||
       !r.word("SEED")||!r.number(seed)||seed!=seed_||
       !r.word("TICK")||!r.number(tick)||tick>max_tick||
       !r.word("NPCS")||!r.number(npc_count))return false;
    const bool upgrading=terrain_.starter_layout()&&version<=3&&expand_legacy_eight&&
                         (npc_count==8||npc_count==100)&&npc_count<people_.size();
    if((version==4)!=terrain_.starter_layout()&&!upgrading)return false;
    const bool legacy_eight=version<=3&&!terrain_.starter_layout()&&expand_legacy_eight&&
                             npc_count==8&&people_.size()==101;
    if(npc_count!=people_.size()-1&&!upgrading&&!legacy_eight)return false;
    std::unique_ptr<Terrain> legacy;
    if(upgrading)legacy=std::make_unique<Terrain>(false);
    const auto& layout=legacy?*legacy:terrain_;

    std::vector<Actor> staged;staged.reserve(npc_count);
    std::set<int> seats;size_t points=0,checks=0,migration_checks=0;const auto stations=staff_stations();
    for(size_t i=0;i<npc_count;i++){
        Actor a;uint32_t space=0;
        if(!read_actor(r,*this,version,people_[i+1],a,points,checks,stations,layout,space))return false;
        if(upgrading&&!migrate_actor_layout(*this,layout,a,space,migration_checks))return false;
        if(a.visiting_room&&!seats.insert(a.room_seat).second)return false;
        staged.push_back(std::move(a));
    }
    if(!r.word("FOES")||!r.number(foe_count)||foe_count>wildlife_.living().size()||
       (upgrading?foe_count!=57:foe_count!=wildlife_.living().size()))return false;
    std::vector<creatures::Creature> foes;foes.reserve(foe_count);
    std::vector<std::vector<Vec>> den_positions(wildlife_.dens().size());
    for(size_t i=0;i<foe_count;i++){
        creatures::Creature c;
        if(!read_creature(r,layout,wildlife_,wildlife_.living()[i],c,version))return false;
        if(upgrading&&(!terrain_.clear(c.pos)||!terrain_.clear(c.goal)))return false;
        auto& neighbours=den_positions[c.den];
        if(version==1)for(auto p:neighbours)if(distance(p,c.pos)<.59999)return false;
        neighbours.push_back(c.pos);
        foes.push_back(c);
    }
    if(!r.word("END")||!r.done())return false;
    if(upgrading)for(size_t i=foe_count;i<wildlife_.living().size();++i){
        auto c=wildlife_.living()[i];c.next=tick+1+mix(c.id^seed_)%32;foes.push_back(c);
    }

    // Commit once, after every record and every identity checks out. Player
    // slot (including command, way and stats) is deliberately untouched.
    for(size_t i=0;i<staged.size();i++)people_[i+1]=std::move(staged[i]);
    for(size_t i=staged.size()+1;i<people_.size();i++)people_[i].next_plan=tick+i%37;
    wildlife_.members_=std::move(foes);
    time_=tick;
    legacy_npcs_=upgrading?npc_count:0;legacy_creatures_=upgrading?foe_count:0;
    return true;
}
}
