#pragma once
#include "ledger.hpp"
#include <tuple>
namespace mmo::items {
enum class LootSource:uint8_t {normal,elite,dungeon_boss,raid_boss};
struct DeathKey {
    uint32_t victim=0,life=0;
    friend bool operator<(DeathKey a,DeathKey b){return std::tie(a.victim,a.life)<std::tie(b.victim,b.life);}
    friend bool operator==(DeathKey a,DeathKey b){return a.victim==b.victim&&a.life==b.life;}
};
struct DeathInput {
    uint8_t victim_kind=3; // combat::Kind::creature, others never issue loot
    DeathKey key{};
    uint64_t event_id=0,tick=0;
    OwnerId killer=0;
    int level=1;
    LootSource source=LootSource::normal;
    Family material=Family::hide;
    int32_t x_centi=0,y_centi=0;
    uint32_t space=0;
    uint8_t roll_table=2; // Persisted by authority; old v1 drops use table 1.
};
struct DropSpec {
    DefinitionId definition=0;
    Quality quality=Quality::common;
    int qty=0;
    std::array<Affix,2> affixes{};
    explicit operator bool()const{return definition!=0;}
};
struct Drop {
    DeathInput death{};
    DropSpec spec{};
    uint64_t expires=0;
    ItemId claimed=0;
};
enum class LootCode:uint8_t {ok,invalid,stale,not_found,not_owner,out_of_range,expired,full};
struct RollResult {LootCode code=LootCode::invalid;bool replay=false,has_drop=false;explicit operator bool()const{return code==LootCode::ok;}};
struct ClaimResult {LootCode code=LootCode::invalid;bool replay=false;ItemId item=0;explicit operator bool()const{return code==LootCode::ok;}};
int grade_for_level(int);
class LootAuthority {
public:
    explicit LootAuthority(uint64_t seed=52):seed_(seed){}
    // Only a confirmed actual overworld creature death may be provided by World.
    RollResult resolve(const DeathInput&);
    ClaimResult claim(Ledger&,OwnerId,DeathKey,uint64_t tick,int32_t x,int32_t y,uint32_t space);
    void expire(uint64_t tick);
    const std::map<DeathKey,Drop>& drops()const{return drops_;}
    const Drop* drop(DeathKey)const;
    uint64_t seed()const{return seed_;}
private:
    uint64_t seed_;
    std::map<uint32_t,DeathInput> last_death_; // high-water life per stable creature
    std::map<DeathKey,Drop> drops_; // unclaimed or short-lived claim receipts
    DropSpec roll(const DeathInput&)const;
    friend std::string encode_loot(const LootAuthority&);
    friend bool decode_loot(std::string_view,LootAuthority&);
};
std::string encode_loot(const LootAuthority&);
bool decode_loot(std::string_view,LootAuthority&);
}
