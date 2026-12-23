#pragma once
#include "catalog.hpp"
#include <map>
#include <string_view>
namespace mmo::items {
enum class Action:uint8_t {move,split,equip,unequip,use};
enum class Code:uint8_t {ok,invalid_owner,stale,invalid_item,invalid_slot,invalid_quantity,full,incompatible,forbidden,in_combat,unavailable,overflow};
struct Request {
    Action action=Action::move; ItemId item=0;
    int from=-1,to=-1,qty=1;
    uint64_t serial=0,expected_revision=0;
};
struct Result {
    Code code=Code::unavailable; bool replay=false; uint64_t revision=0;
    Family consumed=Family::sword;
    explicit operator bool() const {return code==Code::ok;}
};
struct Inventory {
    int job=0; uint64_t revision=0;
    std::array<ItemId,bag_size> bag{};
    std::array<ItemId,equip_size> equipped{};
    Request last{}; Code last_code=Code::unavailable;
    Family last_consumed=Family::sword;
};
class Ledger {
public:
    bool create_owner(OwnerId,int job,bool starter=true);
    const Inventory* inventory(OwnerId)const;
    const Item* item(ItemId)const;
    const std::map<OwnerId,Inventory>& owners()const{return owners_;}
    const std::map<ItemId,Item>& items()const{return items_;}
    uint64_t next_serial(OwnerId)const;
    Bonuses equipment_stats(OwnerId)const;
    Family weapon(OwnerId)const; // sword sentinel if unarmed; check weapon_id
    ItemId weapon_id(OwnerId)const;
    Result request(OwnerId,int job,int level,const Request&,bool in_combat=false,bool use_allowed=false);
    // Authority only; not a UI action. Unique item issued into free bag.
    bool can_grant(OwnerId,DefinitionId,Quality,int qty,std::array<Affix,2> affixes={})const;
    bool can_grant_many(OwnerId,DefinitionId,Quality,int total,std::array<Affix,2> affixes={})const;
    bool grant_many(OwnerId,DefinitionId,Quality,int total,std::array<Affix,2> affixes={});
    ItemId grant(OwnerId,DefinitionId,Quality,int qty,std::array<Affix,2> affixes={});
    // Authority transfer; no UI use until transaction payment is wired.
    bool transfer(OwnerId from,OwnerId to,ItemId,int qty);
    bool valid()const;
private:
    std::map<OwnerId,Inventory> owners_;
    std::map<ItemId,Item> items_;
    ItemId next_id_=1;
    ItemId issue(OwnerId,DefinitionId,Quality,int,bool,std::array<Affix,2>,Location,int);
    Result apply(OwnerId,Inventory&,int job,int level,const Request&,bool,bool);
    void place(ItemId,OwnerId,Location,int);
    friend std::string encode(const Ledger&);
    friend bool decode(std::string_view,Ledger&);
};
std::string encode(const Ledger&);
bool decode(std::string_view,Ledger&);
}
