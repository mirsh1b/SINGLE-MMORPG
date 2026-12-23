#pragma once
#include "terrain.hpp"
#include "../creatures/authoring.hpp"
#include <cstdint>
#include <vector>
namespace mmo {
enum class Job:int { warrior, ranger, mage };
enum class Intent:int { idle, travel, gather, sell, recover, train };
struct Stats {int hp,energy,damage;double speed,reach;};
Stats stats(Job j,int level);
struct Actor {
    uint32_t id{}; Job job{}; Vec pos{},velocity{}; int direction=0;
    int level=1,xp=0,hp=0,energy=0,gold=10,goods=0,actions=0;
    Intent intent=Intent::idle;
    uint64_t next_plan{},next_action{},swift_until{},ready_at{},next_room_visit{},leave_room_at{};
    bool visiting_room=false;
    int room_seat=-1;
    int target=-1; size_t cursor=0;
    std::vector<Vec> way;
};
struct Command {Vec direction{};bool interact=false;};
class World {
public:
    constexpr static double step_seconds=.1;
    explicit World(int npcs=8, uint32_t seed=52);
    void select(Job);
    void command(Command c){command_=c;if(distance(c.direction,{})>0){people_[0].way.clear();people_[0].cursor=0;}}
    bool go_to(Vec);
    void tick();
    bool technique(Actor&);
    bool player_technique(){return technique(people_[0]);}
    double speed(const Actor&)const;
    uint64_t tick_count()const{return time_;}
    const Terrain& terrain()const{return terrain_;}
    const std::vector<Actor>& people()const{return people_;}
    const creatures::Population& wildlife()const{return wildlife_;}
    double price()const{return 3;}
private:
    Terrain terrain_;
    creatures::Population wildlife_;
    std::vector<Actor> people_;
    Command command_;
    uint32_t seed_;
    uint64_t time_=0;
    void think(Actor&);
    bool visit_room(Actor&);
    void move(Actor&,Vec);
    void follow(Actor&);
    void interact(Actor&,int);
    void grant_xp(Actor&,int);
    int near_site(Vec,double)const;
};
}
