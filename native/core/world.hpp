#pragma once
#include "terrain.hpp"
#include "../items/ledger.hpp"
#include "staff_schedule.hpp"
#include "../services/ledger.hpp"
#include "../creatures/authoring.hpp"
#include <cstdint>
#include <vector>
namespace mmo {
enum class Job:int { warrior, ranger, mage };
enum class Intent:int { idle, travel, gather, sell, recover, train };
struct Stats {int hp,energy,damage;double speed,reach;};
Stats stats(Job j,int level);
struct Actor {
    items::Bonuses equipment{};
    uint32_t id{}; Job job{}; Vec pos{},velocity{}; int direction=0;
    int level=1,xp=0,hp=0,energy=0,gold=10,goods=0,actions=0;
    Intent intent=Intent::idle;
    uint64_t next_plan{},next_action{},swift_until{},ready_at{},next_room_visit{},leave_room_at{};
    bool visiting_room=false;
    int room_seat=-1;
    int work_station=0;uint64_t work_retry=0;
    int target=-1; size_t cursor=0;
    std::vector<Vec> way;
};
Stats stats(const Actor&);
struct Command {Vec direction{};bool interact=false;};
class World {
public:
    constexpr static double step_seconds=.1;
    constexpr static int active_population=100;
    explicit World(int npcs=8, uint32_t seed=52);
    void select(Job);
    void command(Command c){command_=c;if(distance(c.direction,{})>0){ledger_.stop_rest(people_[0]);people_[0].way.clear();people_[0].cursor=0;}}
    bool go_to(Vec);
    void tick();
    bool technique(Actor&);
    bool player_technique(){return technique(people_[0]);}
    double speed(const Actor&)const;
    uint32_t seed()const{return seed_;}
    uint64_t tick_count()const{return time_;}
    const Terrain& terrain()const{return terrain_;}
    const std::vector<Actor>& people()const{return people_;}
    const creatures::Population& wildlife()const{return wildlife_;}
    std::vector<StaffStation> staff_stations()const;
    bool staff_present(uint32_t station)const;
    bool station_open(uint32_t station)const;
    uint32_t service_near(const Actor&)const;
    const services::Ledger& ledger()const{return ledger_;}
    services::Result player_service(uint32_t station,services::Action,int amount,uint64_t serial);
    std::string shared_checkpoint()const;
    bool restore_shared(std::string_view input,bool expand_legacy_eight=false);
    std::string service_checkpoint()const;
    bool restore_services(std::string_view);
    std::string personal_wallet()const;
    bool load_personal_wallet(std::string_view);
    Actor& player(){return people_[0];}
    int slot_id()const{return slot_+1;}
    bool use_profile(int slot,Job job);
    items::OwnerId owner(const Actor&a)const{return a.id==1?items::profile(slot_):items::npc(a.id);}
    const items::Ledger& gear()const{return gear_;}
    items::Ledger& gear(){return gear_;}
    bool restore_items(std::string_view blob);
    void sync_equipment(Actor&);
    bool migrate_bag(Actor&);
    bool migrate_residents();
    int bag_food(const Actor&)const;
    services::Result eat_bag(Actor&,const services::Request&);
    items::Result item_request(Actor&,const items::Request&,bool in_combat=false);
    double price()const{return 3;}
private:
    Terrain terrain_;
    creatures::Population wildlife_;
    std::vector<Actor> people_;
    services::Ledger ledger_;
    items::Ledger gear_;int slot_=0;
    void start_services();
    services::Result service(Actor&,uint32_t,services::Action,int,uint64_t);
    Command command_;
    uint32_t seed_;
    uint64_t time_=0;
    void think(Actor&);
    bool visit_room(Actor&);
    bool work_shift(Actor&);
    void move(Actor&,Vec);
    void follow(Actor&);
    void interact(Actor&,int);
    void grant_xp(Actor&,int);
    int near_site(Vec,double)const;
};
}
