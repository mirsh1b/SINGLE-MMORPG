#pragma once
#include "types.hpp"
#include "personality.hpp"
#include <cstdint>
#include <map>
#include <tuple>
#include <vector>

namespace mmo::combat::ai {
// Every coordinate is signed centi-fine (100 = one existing native tile).
struct Point {
    int32_t x=0,y=0;
    friend bool operator==(Point a,Point b){return a.x==b.x&&a.y==b.y;}
    friend bool operator!=(Point a,Point b){return !(a==b);}
};
Point position(const FighterView&);
double distance(Point,Point);
struct Ground {
    virtual ~Ground()=default;
    virtual bool clear(uint32_t space,Point)const=0;
    virtual bool reachable(uint32_t space,Point from,Point to)const=0;
    virtual bool protected_zone(uint32_t space,Point)const=0;
};
enum class Phase:uint8_t { patrol,alert,chase,fight,retreat,return_home,recover,peaceful };
enum class MoveMode:uint8_t {
    patrol,hold,seek,evade,return_home,peaceful,recover,trade
};
struct MobProfile {
    const char* key="";
    int aggro=0,assist=0,leash_bonus=0,leash_cap=0,speed=120;
    bool hostile=true,elite=false,ranged=false,avoid_cast=false;
    int hp_bp=10000,armor_bp=0,auto_damage_bp=10000,reach=130;
    uint16_t auto_windup=5,auto_period=18,respawn_seconds=30;
    SkillId special=0,extra=0;
};
const MobProfile& profile(int kind);
int monster_hp(int kind,int level);
int monster_damage(int level);
int monster_armor(int kind,int level);
const std::vector<AbilityDef>& monster_abilities();
const AbilityDef* monster_ability(SkillId);
struct Threat {
    Ref actor{};
    int64_t value=0;
    uint64_t last_tick=0;
};
struct Brain {
    Ref owner{},target{},assist_leader{};
    Phase phase=Phase::patrol;
    uint64_t next_scan=0,alert_until=0,blocked_since=0,next_plan=0,
             next_serial=1,last_event=0,last_motion_check=0,last_progress_tick=0;
    Point last_position{},planned_goal{};
    bool had_goal=false,guard_used=false,recovery_announced=false;
    std::vector<Threat> threat;
};
struct Unit {
    FighterView fighter{};
    Snapshot state{};
    int species=-1,den=-1;
    Point home{},den_center{};
    int roam=500,speed=380,goods=0;
    Phase phase=Phase::patrol;
    Ref desired_target{},assist_leader{};
    bool assigned_service=false,available_for_farm=true; // World service / life
    bool on_site_trip=false;
    unsigned pursuers=0;
    std::vector<SkillId> skills; // available class active abilities, not guessed
};
class SenseIndex {
public:
    explicit SenseIndex(const std::vector<Unit>&);
    const Unit* find(Ref)const;
    std::vector<const Unit*> nearby(uint32_t space,Point,int radius)const;
    const std::vector<Unit>& all()const{return units_;}
    const std::vector<const Unit*>& creatures()const{return creatures_;}
    const std::vector<const Unit*>& den_members(uint32_t space,int den)const;
    std::vector<const Unit*> nearby_casts(uint32_t space,Point,int radius)const;
    std::pair<unsigned,unsigned> crowd_around(const Unit& target,const Unit& observer)const;
private:
    const std::vector<Unit>& units_;
    std::map<Ref,const Unit*> ids_;
    using Buckets=std::map<std::tuple<uint32_t,int,int>,std::vector<const Unit*>>;
    Buckets buckets_,casts_;
    std::vector<const Unit*> creatures_;
    std::map<std::pair<uint32_t,int>,std::vector<const Unit*>> dens_;
    struct Crowd {unsigned total=0;std::map<uint32_t,unsigned> party;};
    mutable std::map<Ref,Crowd> mob_crowd_;
    std::vector<const Unit*> nearby_in(const Buckets&,uint32_t,Point,int)const;
};
struct Context {
    uint64_t tick=0,world_seed=52;
    const SenseIndex& senses;
    const Rules& rules;
    const Ground& ground;
};
struct Decision {
    MoveMode move=MoveMode::hold;
    Point goal{};
    int speed=0;
    Ref desired_target{};
    bool reached_home=false;
    std::vector<Request> requests;
};
// One call per real tick; events are read once by stable event.id. No HP, XP,
// item, respawn or position is changed in this policy. U adapts movement through
// the authoritative Terrain, commands through Battle::submit.
void observe_events(Brain&,Ref self,const std::vector<Event>&,uint64_t tick);
Decision mob_policy(Brain&,const Unit&,const Context&);
Decision npc_policy(Brain&,const Unit&,const Context&);
}
