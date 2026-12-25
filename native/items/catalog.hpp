#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include <array>
namespace mmo::items {
using OwnerId=uint64_t;
using ItemId=uint64_t;
using DefinitionId=uint32_t;
constexpr OwnerId profile_base=uint64_t(1)<<32;
constexpr OwnerId profile(int slot){return slot>=0&&slot<5?profile_base+uint64_t(slot)+1:0;}
constexpr OwnerId npc(uint32_t actor){return actor>=2&&actor<=2000?actor:0;}
constexpr bool valid_owner(OwnerId o){return (npc(uint32_t(o))==o&&o!=0)||(o>profile_base&&o<=profile_base+5);}
enum class Family:uint8_t { sword=1,bow,staff,shield,head,body,legs,boots,amulet,food,hp_tonic,mp_tonic,ore,wood,hide,fiber,herb,catalyst,legacy_material,greatsword };
enum class EquipSlot:int { main_hand,off_hand,head,body,legs,boots,accessory,none=-1 };
enum class Quality:uint8_t { common,fine,rare,master };
enum class AffixKind:uint8_t { none,damage,armor,hp,mp,crit_bp,speed_bp };
enum class Location:uint8_t { bag,equipped,escrow,bank };
constexpr size_t bag_size=30,equip_size=7,bank_size=60;
struct Bonuses {
    int damage=0,armor=0,hp=0,mp=0,crit_bp=0,speed_bp=0;
    Bonuses& operator+=(const Bonuses&);
};
struct Affix {AffixKind kind=AffixKind::none;int amount=0;};
struct Definition {
    DefinitionId id=0;
    Family family=Family::sword;
    int grade=1,required_level=1,required_class=-1,max_stack=1;
    EquipSlot slot=EquipSlot::none;
    bool two_handed=false;
    Bonuses base{};
    std::string name,icon;
};
struct Item {
    ItemId id=0;
    DefinitionId definition=0;
    Quality quality=Quality::common;
    int qty=1;
    bool starter=false;
    std::array<Affix,2> affixes{};
    OwnerId owner=0;
    Location location=Location::bag;
    int slot=-1;
    uint64_t escrow_listing=0;
};
const std::vector<Definition>& catalog();
const Definition* definition(DefinitionId);
DefinitionId def_id(Family family,int grade,int variant=0);
const char* slot_key(EquipSlot);
const char* family_key(Family);
bool valid_item(const Item&);
bool stack_compatible(const Item&,const Item&);
Bonuses bonuses(const Item&);
bool class_ok(const Definition&,int job,int level);
}
