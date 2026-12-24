#include "rules.hpp"
#include "../core/layout_migration.hpp"
#include <memory>
#include "../combat/ai_checkpoint.hpp"
#include <charconv>
#include <iomanip>
#include <limits>
#include <locale>
#include <sstream>
#include <set>
#include <cmath>

namespace mmo::encounter {
using namespace combat;
namespace {
constexpr uint64_t max_tick=UINT64_MAX-1000000;
constexpr size_t max_bytes=96*1024*1024,max_paths=65536,max_total_points=1000000;
class Reader {
    std::istringstream in;
public:
    explicit Reader(std::string_view s):in(std::string(s)){in.imbue(std::locale::classic());}
    bool word(std::string_view expected){std::string t;return bool(in>>t)&&t==expected;}
    template<class T>bool number(T&v){
        std::string t;if(!(in>>t)||t.empty()||t.size()>32)return false;
        T n{};auto end=t.data()+t.size();auto r=std::from_chars(t.data(),end,n);
        if(r.ec!=std::errc{}||r.ptr!=end)return false;
        if constexpr(std::is_floating_point_v<T>)if(!std::isfinite(n))return false;
        v=n;return true;
    }
    bool time(uint64_t&v){return number(v)&&v<=max_tick;}
    bool flag(bool&v){int x;if(!number(x)||x<0||x>1)return false;v=x!=0;return true;}
    bool ref(Ref&r,bool empty=false){
        int kind=0;if(!number(kind)||kind<1||kind>3||!number(r.id)||!number(r.life))return false;
        r.kind=Kind(kind);return bool(r)||(empty&&r.id==0&&r.life==0);
    }
    bool vec(Vec&p){return number(p.x)&&number(p.y);}
    bool block(std::string_view label,std::string& value,size_t cap){
        size_t n=0;if(!word(label)||!number(n)||n>cap||in.get()!='\n')return false;
        value.resize(n);
        if(n&&!in.read(value.data(),std::streamsize(n)))return false;
        return in.get()=='\n';
    }
    bool done(){in>>std::ws;return in.eof();}
};
void ref(std::ostream&out,Ref r){out<<int(r.kind)<<' '<<r.id<<' '<<r.life<<' ';}
void vec(std::ostream&out,Vec p){out<<p.x<<' '<<p.y<<' ';}
void block(std::ostream&out,const char* label,const std::string&blob){out<<label<<' '<<blob.size()<<'\n'<<blob<<'\n';}
bool valid_pos(const World&w,uint32_t space,Vec p){
    return std::isfinite(p.x)&&std::isfinite(p.y)&&std::abs(p.x)<10000&&std::abs(p.y)<10000&&w.combat_clear(space,p);
}
}
std::string Encounter::checkpoint(const World&w)const{
    std::ostringstream out;out.imbue(std::locale::classic());out<<std::setprecision(std::numeric_limits<double>::max_digits10);
    out<<"SINGLE_ENCOUNTER 1\nSEED "<<seed_<<" TICK "<<w.tick_count()<<"\nLIVES "<<lives_.size()<<'\n';
    for(auto&[key,l]:lives_){
        ref(out,{key.first,key.second,l.generation});
        out<<l.space<<' '<<l.respawn_due<<' '<<l.serial<<' '<<l.hp<<' '<<l.resource<<' ';vec(out,l.home);out<<'\n';
    }
    out<<"MOTION "<<motion_.size()<<'\n';
    for(auto&[r,m]:motion_){
        ref(out,r);out<<m.goal.x<<' '<<m.goal.y<<' '<<int(m.active)<<' '<<m.cursor<<' '<<m.retry<<' '<<m.way.size()<<' ';
        for(auto p:m.way)vec(out,p);
        out<<'\n';
    }
    out<<"INPUT ";ref(out,pending_selection_);out<<last_selected_tick_<<' '<<last_manual_tick_<<'\n';
    block(out,"BRAINS",ai::encode_brains(brains_));
    block(out,"BATTLE",battle_.checkpoint());
    block(out,"LOOT",items::encode_loot(loot_));
    out<<"END\n";return out.str();
}
bool Encounter::restore(std::string_view blob,World&w){
    if(blob.empty()){
        // New/legacy pre-combat world has no pending battle state. The
        // first Battle::step starts at the existing saved World tick + 1.
        Encounter fresh(w.seed());fresh.initialize(w);
        for(auto&a:w.people())if(a.hp<=0)return false; // dead state requires real due/life data
        *this=std::move(fresh);return true;
    }
    if(blob.size()>max_bytes)return false;
    Reader r(blob);unsigned version=0;uint32_t seed=0;uint64_t tick=0;size_t count=0;
    if(!r.word("SINGLE_ENCOUNTER")||!r.number(version)||version!=1||
       !r.word("SEED")||!r.number(seed)||seed!=w.seed()||
       !r.word("TICK")||!r.time(tick)||tick!=w.tick_count()||
       !r.word("LIVES")||!r.number(count)||count>w.people().size()+w.wildlife().living().size()+4)return false;
    Encounter next(seed);
    const bool upgrading=w.upgrading_legacy_layout();
    const size_t prior_npcs=upgrading?w.legacy_npcs():w.people().size()-1;
    const size_t prior_foes=upgrading?w.legacy_creatures():w.wildlife().living().size();
    if(prior_npcs+1>w.people().size()||prior_foes>w.wildlife().living().size()||
       count>prior_npcs+prior_foes+5)return false;
    std::set<uint32_t> old_foes;
    for(size_t i=0;i<prior_foes;++i)old_foes.insert(w.wildlife().living()[i].id);
    auto prior_ref=[&](Ref k){
        if(!k)return true;
        if(k.kind==Kind::player)return k.id>=1&&k.id<=5;
        if(k.kind==Kind::npc)return k.id>=2&&k.id<=prior_npcs+1;
        return k.kind==Kind::creature&&old_foes.count(k.id)!=0;
    };
    std::unique_ptr<Terrain> legacy;if(upgrading)legacy=std::make_unique<Terrain>(false);
    auto position_in_saved_layout=[&](uint32_t space,Vec p){
        if(!space&&legacy)return std::isfinite(p.x)&&std::isfinite(p.y)&&legacy->clear(p);
        return valid_pos(w,space,p);
    };
    auto current_actor=[&](Ref k)->const Actor*{
        if(k.kind==Kind::player)return k.id==uint32_t(w.slot_id())?&w.people()[0]:nullptr;
        if(k.kind==Kind::npc&&k.id>=2&&k.id<=w.people().size())return &w.people()[k.id-1];
        return nullptr;
    };
    for(size_t i=0;i<count;i++){
        Ref key;Life l;
        if(!r.ref(key)||!prior_ref(key)||!r.number(l.space)||!r.time(l.respawn_due)||!r.number(l.serial)||
           !r.number(l.hp)||!r.number(l.resource)||!r.vec(l.home)||!position_in_saved_layout(0,l.home))return false;
        if(upgrading&&!repair_layout_point(*legacy,w.terrain(),l.home))return false;
        l.generation=key.life;
        if(key.kind==Kind::creature){
            if(l.space!=0||l.resource!=0)return false;
            auto at=std::find_if(w.wildlife().living().begin(),w.wildlife().living().end(),[&](auto&c){return c.id==key.id;});
            if(at==w.wildlife().living().end()||l.home.x!=at->home.x||l.home.y!=at->home.y||
               l.hp<0||l.hp>ai::monster_hp(at->kind,at->level)||!valid_pos(w,0,at->pos)||protected_city(w,at->pos)||
               (l.hp>0&&l.respawn_due))return false;
        }else{
            if(l.hp||l.resource||key.id==0)return false;
            const auto*a=current_actor(key);
            if(a){if((l.space&&!w.arena_owns_space(l.space,key))||!valid_pos(w,l.space,a->pos)||(a->hp>0&&l.respawn_due)||(a->hp==0&&!l.space&&!l.respawn_due))return false;}
            else if(key.kind!=Kind::player||key.id>5||l.space||l.respawn_due)return false;
        }
        if(!next.lives_.emplace(Key{key.kind,key.id},l).second)return false;
    }
    for(size_t i=0;i<=prior_npcs;++i){
        auto key=next.actor_ref(w,w.people()[i]);
        if(!next.life(key.kind,key.id))return false;
    }
    for(size_t i=0;i<prior_foes;++i)
        if(!next.life(Kind::creature,w.wildlife().living()[i].id))return false;
    auto active_ref=[&](Ref key){auto*l=next.life(key.kind,key.id);return l&&l->generation==key.life;};
    if(!r.word("MOTION")||!r.number(count)||count>next.lives_.size())return false;
    size_t total=0;
    for(size_t i=0;i<count;i++){
        Ref key;Motion m;size_t n=0;
        if(!r.ref(key)||!active_ref(key)||!r.number(m.goal.x)||!r.number(m.goal.y)||!r.flag(m.active)||
           !r.number(m.cursor)||!r.time(m.retry)||!r.number(n)||n>max_paths||n>max_total_points-total||m.cursor>n)return false;
        if(key.kind!=Kind::creature&&n)return false; // Actor owns route
        auto*l=next.life(key.kind,key.id);
        if(m.active&&!position_in_saved_layout(l->space,fine(m.goal)))return false;
        if(m.active&&upgrading&&!l->space){
            Vec goal=fine(m.goal);if(!repair_layout_point(*legacy,w.terrain(),goal))return false;
            m.goal=centi(goal);
        }
        m.way.reserve(n);
        for(size_t j=0;j<n;j++){
            Vec p;if(!r.vec(p)||!position_in_saved_layout(l->space,p))return false;
            // Only creature paths live here; old camps and their whole
            // traversable leash are unchanged by the appended starter zones.
            if(upgrading&&!l->space&&!w.terrain().clear(p))return false;
            m.way.push_back(p);
        }
        total+=n;
        if(!next.motion_.emplace(key,std::move(m)).second)return false;
    }
    if(!r.word("INPUT")||!r.ref(next.pending_selection_,true)||(upgrading&&!prior_ref(next.pending_selection_))||!r.time(next.last_selected_tick_)||
       !r.number(next.last_manual_tick_)||(next.last_manual_tick_!=UINT64_MAX&&next.last_manual_tick_>tick))return false;
    std::string brain,battle,loot;
    if(!r.block("BRAINS",brain,32*1024*1024)||!r.block("BATTLE",battle,32*1024*1024)||
       !r.block("LOOT",loot,32*1024*1024)||!r.word("END")||!r.done())return false;
    if(!ai::decode_brains(brain,next.brains_))return false;
    for(auto&[key,b]:next.brains_){
        if(!active_ref(key)||b.owner!=key)return false;
        if(upgrading&&(!prior_ref(b.target)||!prior_ref(b.assist_leader)))return false;
        if(upgrading)for(auto&t:b.threat)if(!prior_ref(t.actor))return false;
    }
    if(upgrading){
        // Initialize only the new suffix. Existing generations, HP, due
        // respawns, serials, combat snapshots and AI memory remain untouched.
        for(size_t i=prior_npcs+1;i<w.people().size();++i){
            auto&a=w.people()[i];auto& l=next.ensure(Kind::npc,a.id);l.home=a.pos;
        }
        for(size_t i=prior_foes;i<w.wildlife().living().size();++i){
            auto&c=w.wildlife().living()[i];auto&l=next.ensure(Kind::creature,c.id);
            l.home=c.home;l.hp=ai::monster_hp(c.kind,c.level);
        }
    }
    auto f=next.views(w);
    if(upgrading)f.erase(std::remove_if(f.begin(),f.end(),[&](const auto&v){return !prior_ref(v.ref);}),f.end());
    WorldRules rules(w);
    if(!next.battle_.restore(battle,f,rules)||
       (next.battle_.last_tick()!=0&&next.battle_.last_tick()!=tick))return false;
    if(!items::decode_loot(loot,next.loot_)||next.loot_.seed()!=seed)return false;
    *this=std::move(next);return true;
}
}
