#pragma once
#include "terrain.hpp"
#include "foot_traffic.hpp"
#include "../items/ledger.hpp"
#include "../encounter/encounter.hpp"
#include "../arena/world_adapter.hpp"
#include "staff_schedule.hpp"
#include "market_world.hpp"
#include "../services/ledger.hpp"
#include "../creatures/authoring.hpp"
#include <cstdint>
#include <vector>
namespace mmo {
enum class Job:int { warrior=0, ranger=1, mage=2, greatsword=3 };
enum class Intent:int { idle, travel, gather, sell, recover, stroll };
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
    constexpr static int active_population=1999;
    explicit World(int npcs=8, uint32_t seed=52,bool starter_layout=false);
    void select(Job);
    void command(Command c);
    bool go_to(Vec);
    void tick(const MarketWalletResolver& inactive_wallet={});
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
    // Set only by a validated explicit old-layout restore. Outer transactional
    // restore calls finish_layout_migration after dependent stores succeed.
    bool upgrading_legacy_layout()const{return legacy_creatures_!=0;}
    size_t legacy_npcs()const{return legacy_npcs_;}
    size_t legacy_creatures()const{return legacy_creatures_;}
    void finish_layout_migration(){legacy_npcs_=legacy_creatures_=0;}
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
    bool restore_items(std::string_view blob,size_t legacy_npcs=0);
    void sync_equipment(Actor&);
    bool migrate_bag(Actor&);
    bool migrate_residents();
    int bag_food(const Actor&)const;
    services::Result eat_bag(Actor&,const services::Request&);
    items::Result item_request(Actor&,const items::Request&,bool in_combat=false);
    bool select_at(Vec p){return encounter_.select_at(*this,p);}
    bool cycle_target(){return encounter_.cycle_target(*this);}
    bool toggle_auto(){return encounter_.toggle_auto(*this);}
    bool cast_skill(combat::SkillId id){return encounter_.cast_skill(*this,id);}
    combat::Ref player_ref()const{return encounter_.player_ref(*this);}
    combat::Ref combat_ref(const Actor& a)const{return encounter_.actor_ref(*this,a);}
    uint32_t combat_space(const Actor& a)const{return encounter_.space(*this,a);}
    bool transfer_combat(Actor& a,uint32_t s,Vec p,bool refill){return encounter_.transfer(*this,a,s,p,refill);}
    combat::SubmitCode submit_combat(Actor& a,combat::CommandKind k,combat::Ref t={},combat::SkillId id=0){return encounter_.command(*this,a,k,t,id);}
    bool combat_clear(uint32_t space,Vec)const;
    bool combat_los(uint32_t space,Vec,Vec)const;
    std::vector<Vec> combat_path(uint32_t space,Vec,Vec)const;
    Vec combat_move(uint32_t space,Vec,Vec delta)const;
    std::vector<combat::FighterRead> fight_units()const{return encounter_.read(*this);}
    combat::Snapshot fight_view(combat::Ref r)const{return encounter_.view(r);}
    const std::vector<combat::Event>& fight_events()const{return encounter_.events();}
    std::string encounter_checkpoint()const{return encounter_.checkpoint(*this);}
    bool restore_encounter(std::string_view s){return encounter_.restore(s,*this);}
    const items::LootAuthority& loot()const{return encounter_.loot();}
    items::ClaimResult claim_loot(items::DeathKey k){return encounter_.claim(*this,k);}
    bool profile_switch_allowed()const{return encounter_.profile_available(*this);}
    void leave_combat_profile(){encounter_.leave_profile(*this);}
    arena::WorldStatus arena_status()const{return arena_.status(*this,people_[0]);}
    arena::EnqueueCode arena_enqueue(bool consent){return arena_.enqueue(*this,people_[0],consent);}
    bool arena_cancel(){return arena_.cancel(*this,people_[0]);}
    bool leave_arena_profile(){return arena_.leave_profile(*this);}
    bool arena_lobby_step(Actor&a){return arena_.npc_lobby_step(*this,a);}
    bool arena_lobby_busy(const Actor&a)const{return arena_.npc_lobby_busy(*this,a);}
    bool arena_owns_space(uint32_t s,combat::Ref r)const{return arena_.owns_space(s,r);}
    bool arena_owner_space(uint32_t s,items::OwnerId owner)const{return arena_.owns_source_space(s,owner);}
    Actor arena_player_projection()const{return arena_.projected_player(*this);}
    std::string arena_player_checkpoint()const{return arena_.player_checkpoint(*this);}
    bool restore_arena_player(std::string_view s){return arena_.restore_player(*this,s);}
    bool arena_validate_restored()const{return arena_.validate_restored(*this);}
    std::string arena_checkpoint()const{return arena_.checkpoint();}
    bool restore_arena(std::string_view s,bool resume=false){return arena_.restore(s,resume);}
    bool arena_migrate_legacy_clock(){return arena_.migrate_legacy_clock(*this);}
    void arena_prepare(){arena_.prepare(*this);}
    std::vector<arena::ReturnOrder> arena_returns()const{return arena_.returns();}
    arena::Rating arena_rating(items::OwnerId owner)const{return arena_.rating(owner);}
    const items::Market& market()const{return market_;}
    items::MarketAccess market_access(const Actor&)const;
    items::MarketResult market_request(Actor&,const items::MarketRequest&,const MarketWalletResolver& inactive_wallet={});
    std::string market_checkpoint()const;
    bool restore_market(std::string_view);
    int material_count(const Actor&)const;
    int trade_gear_count(const Actor&)const;
    int resource_stock(int site)const;
    bool market_goal_active(uint32_t actor_id)const;
    double price()const{return 3;}
private:
    friend class encounter::Encounter;
    friend class arena::WorldAdapter;
    size_t legacy_npcs_=0,legacy_creatures_=0;
    Terrain terrain_;
    creatures::Population wildlife_;
    std::vector<Actor> people_;
    FootTraffic traffic_;
    services::Ledger ledger_;
    items::Ledger gear_;int slot_=0;
    items::Market market_;
    std::map<uint32_t,EconomyTrip> economy_trips_;
    std::vector<ResourceState> resources_;
    uint64_t merchant_next_=0;
    const MarketWalletResolver* tick_wallets_=nullptr; // only during synchronous tick
    void start_market();
    bool market_visit(Actor&,int sell_at);
    void market_merchant(Actor&);
    bool resource_harvest(Actor&,int);
    bool resource_possible(const Actor&,int)const;
    int* market_wallet(items::OwnerId,const MarketWalletResolver&);
    bool start_economy_trip(Actor&,EconomyGoal,items::ItemId preferred_sale=0);
    void stop_economy_trip(Actor&,uint64_t retry);
    bool market_use_food(Actor&);
    encounter::Encounter encounter_;
    arena::WorldAdapter arena_;
    void start_services();
    services::Result service(Actor&,uint32_t,services::Action,int,uint64_t);
    Command command_;
    uint32_t seed_;
    uint64_t time_=0;
    void think(Actor&);
    bool visit_room(Actor&);
    bool leisure_walk(Actor&,bool needs_recovery);
    bool work_shift(Actor&);
    void move(Actor&,Vec);
    void follow(Actor&);
    void interact(Actor&,int);
    void grant_xp(Actor&,int);
    int near_site(Vec,double)const;
};
}
