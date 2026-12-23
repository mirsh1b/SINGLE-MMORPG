#pragma once
#include "../core/terrain.hpp"
#include <cstdint>
#include <map>
#include <string_view>
#include <string>
#include <vector>

namespace mmo {
struct Actor;
namespace services {
enum class Kind:uint8_t { vendor, bank, rest };
enum class Action:uint8_t { buy_food, deposit, withdraw, begin_rest, end_rest, consume_food };
enum class Code:uint8_t {
    ok, invalid_amount, stale, unavailable, too_far, invalid_staff,
    insufficient_gold, insufficient_stock, insufficient_bank,
    full, overflow, not_resting, already_resting, invalid_actor
};
constexpr double service_reach=2.0;
constexpr uint32_t max_seats=512;
constexpr double seat_reach=.5;
struct Station {
    uint32_t id=0;
    Kind kind=Kind::vendor;
    uint32_t staff_id=0; // zero only for unstaffed rest areas
    Vec position{};
    int price=0, stock=0, capacity=0;
    bool open=true;
    int occupants=0; // derived from account rest sessions, never supplied by UI
    std::vector<Vec> seats; // exact traversable seat positions for rest stations
    std::vector<uint32_t> seat_actors; // derived occupant IDs; zero means vacant
};
struct Request {
    uint32_t station=0;
    Action action=Action::buy_food;
    int amount=0;
    uint64_t serial=0;
};
struct Result {
    Code code=Code::unavailable;
    bool replay=false;
    explicit operator bool() const { return code==Code::ok; }
};
struct Account {
    int bank=0,food=0;
    uint32_t rest_station=0;
    int rest_seat=-1;
    uint64_t last_rest_tick=0;
    Request last{};
    Code last_code=Code::unavailable;
};

class Ledger {
public:
    bool add_station(Station);
    bool set_open(uint32_t,bool);
    const Station* station(uint32_t) const;
    const std::map<uint32_t,Station>& stations() const { return stations_; }
    Account account(uint32_t actor) const;
    uint64_t next_serial(uint32_t actor) const;
    // Per-character local profile: excludes world stock, NPCs, gold/HP/MP and seats.
    std::string export_profile(uint32_t actor_id) const;
    bool import_profile(Actor&,std::string_view blob);
    Result execute(Actor& customer,Actor* staff,const Request&,uint64_t tick,bool purchase_space=true);
    // Authority-only bridge for migrating old food into real item ownership.
    // Execute the same serial/receipt/health validation against a real bag quantity.
    Result consume_bag(Actor&,const Request&,uint64_t tick,int available);
    int extract_food(uint32_t actor);
    bool advance_rest(Actor&,uint64_t tick);
    void stop_rest(Actor&);
private:
    std::map<uint32_t,Station> stations_;
    std::map<uint32_t,Account> accounts_;
    Code apply(Actor&,Actor*,Account&,const Request&,uint64_t,bool);
    void release(Account&);
    friend std::string encode(const Ledger&,const std::vector<Actor>&,uint64_t);
    friend bool decode(std::string_view,Ledger&,std::vector<Actor>&,uint64_t);
};
} // namespace services
} // namespace mmo
