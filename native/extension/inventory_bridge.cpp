#include "world_bridge.hpp"
#include <algorithm>
namespace godot {
namespace {
using namespace mmo::items;
String txt(const std::string&s){return String::utf8(s.data(),int(s.size()));}
const char* statkey(AffixKind k){
    const char* names[]={"","attack","defense","hp","energy","crit_bp","speed_bp"};return names[int(k)];
}
Dictionary numbers(Bonuses b){
    Dictionary d;
    if(b.damage)d["attack"]=b.damage;if(b.armor)d["defense"]=b.armor;
    if(b.hp)d["hp"]=b.hp;if(b.mp)d["energy"]=b.mp;if(b.crit_bp)d["crit_bp"]=b.crit_bp;
    if(b.speed_bp)d["speed_bp"]=b.speed_bp;return d;
}
String icon(Family f){
    const char* names[]={"","iron_sword","bow","staff","shield","helmet","body","legs","boots","amulet","herb","health_potion","mana_potion","ore","wood","leather","cloth","herb","gem","ore","greatsword"};
    const auto i=unsigned(f);return i<sizeof(names)/sizeof(*names)?names[i]:"ore";
}
Variant entry(const Ledger& l,ItemId id){
    auto*i=l.item(id);if(!i)return Variant();auto*d=definition(i->definition);if(!d)return Variant();
    Dictionary r;r["instanceId"]=int64_t(i->id);r["definitionId"]=int64_t(i->definition);r["name"]=txt(d->name);
    r["qty"]=i->qty;r["quality"]=int(i->quality);r["grade"]=d->grade;r["requiredLevel"]=d->required_level;
    r["requiredClass"]=d->required_class;r["equipSlot"]=slot_key(d->slot);r["icon"]=icon(d->family);
    r["kind"]=d->slot!=EquipSlot::none?"equipment":(d->family>=Family::food&&d->family<=Family::mp_tonic)?"consumable":"material";
    auto copy=*i;copy.affixes={};r["stats"]=numbers(bonuses(copy));Array affixes;
    for(auto x:i->affixes)if(x.kind!=AffixKind::none){Dictionary a;a["stat"]=statkey(x.kind);a["value"]=x.amount;affixes.append(a);}
    r["affixes"]=affixes;return r;
}
int slot_index(Variant v){
    if(v.get_type()==Variant::INT)return int(v);
    if(v.get_type()==Variant::STRING){for(int i=0;i<7;i++)if(String(v)==slot_key(EquipSlot(i)))return i;}
    return -1;
}
}
Dictionary WorldBridge::ranking_stats()const{
    Dictionary result;for(const auto&a:world_.people()){
        auto rating=world_.arena_rating(world_.owner(a));Dictionary row;row["elo"]=rating.elo;row["wins"]=int64_t(rating.wins);row["losses"]=int64_t(rating.losses);row["draws"]=int64_t(rating.draws);row["gearScore"]=world_.gear().gear_score(world_.owner(a));result[int(a.id)]=row;
    }return result;
}
Dictionary WorldBridge::inventory_state()const{
    Dictionary out;if(!started_||!roster_.current())return out;
    auto& p=world_.people()[0];auto id=world_.owner(p);auto& gear=world_.gear();auto*inv=gear.inventory(id);if(!inv)return out;
    out["revision"]=int64_t(inv->revision);out["gearScore"]=gear.gear_score(id);out["gold"]=p.gold;out["bankBalance"]=world_.ledger().account(1).bank;
    Dictionary c;c["name"]=player_name();c["job"]=int(p.job);c["level"]=p.level;out["character"]=c;
    auto cap=mmo::stats(p);auto b=gear.equipment_stats(id);Dictionary s;s["attack"]=cap.damage;s["defense"]=b.armor;s["hp"]=cap.hp;s["energy"]=cap.energy;out["characterStats"]=s;
    Array bag;for(auto item:inv->bag)bag.append(entry(gear,item));out["bag"]=bag;
    bool bank_allowed=p.hp>0&&world_.service_near(p)==1003&&world_.station_open(1003)&&world_.profile_switch_allowed();
    out["bankAllowed"]=bank_allowed;
    Array bank;if(bank_allowed)for(auto item:inv->bank)bank.append(entry(gear,item));out["bank"]=bank;
    Dictionary eq;for(int i=0;i<7;i++)eq[slot_key(EquipSlot(i))]=entry(gear,inv->equipped[i]);out["equipped"]=eq;
    return out;
}
bool WorldBridge::market_near()const{
    return started_&&world_.market_access(world_.people().front()).allowed;
}
Dictionary WorldBridge::market_state()const{
    Dictionary out;if(!started_||!roster_.current())return out;
    const auto& p=world_.people().front();const auto own=world_.owner(p);const auto& gear=world_.gear();
    const auto access=world_.market_access(p);out["marketId"]=int(access.market);out["marketAllowed"]=access.allowed;
    out["currentTick"]=int64_t(world_.tick_count());out["marketName"]=String::utf8("Торговая площадь Липовца");
    if(!access.allowed)return out;
    const auto* inv=gear.inventory(own);if(!inv)return out;
    out["gold"]=p.gold;out["revision"]=int64_t(inv->revision);Array bag;
    for(auto id:inv->bag)bag.append(entry(gear,id));out["bag"]=bag;
    Array rows;const auto& listings=world_.market().listings();
    for(auto it=listings.rbegin();it!=listings.rend();++it){const auto& l=it->second;
        if(l.market!=access.market)continue;
        if(l.seller!=own&&l.state!=ListingState::active)continue;
        Dictionary r;r["listingId"]=int64_t(l.id);r["sellerOwnerId"]=int64_t(l.seller);r["isMine"]=l.seller==own;
        if(l.seller>profile_base&&l.seller<=profile_base+5)r["sellerName"]=txt(roster_.slots[size_t(l.seller-profile_base-1)].name);
        const auto* escrow=gear.escrow_item(l.id);const auto id=escrow?escrow->id:l.original_item;
        r["item"]=entry(gear,id);r["instanceId"]=int64_t(id);r["unitPrice"]=l.unit_price;
        r["originalQty"]=l.original_qty;r["remainingQty"]=l.remaining;r["postedTick"]=int64_t(l.posted);
        r["expiresTick"]=int64_t(l.expires);r["listingRevision"]=int64_t(l.revision);r["state"]=int(l.state);rows.append(r);
    }
    out["listings"]=rows;return out;
}
int WorldBridge::market_action(String name,Dictionary d){
    if(!started_||!roster_.current()||!market_near())return int(MarketCode::forbidden);
    MarketRequest r;if(name=="list")r.action=MarketAction::list;else if(name=="buy")r.action=MarketAction::buy;
    else if(name=="cancel")r.action=MarketAction::cancel;else if(name=="claim")r.action=MarketAction::claim;else return int(MarketCode::invalid);
    auto n=[&](const char*k)->int64_t{return d.has(k)&&d[k].get_type()==Variant::INT?int64_t(d[k]):-1;};
    if(n("expectedRevision")<0)return int(MarketCode::invalid);
    if((r.action==MarketAction::buy||r.action==MarketAction::list)&&(n("qty")<1||n("qty")>1000000||n("unitPrice")<1||n("unitPrice")>1000000000||n("instanceId")<1))return int(MarketCode::invalid);
    if(r.action!=MarketAction::list&&(n("listingId")<1||n("listingRevision")<1))return int(MarketCode::invalid);
    if(r.action==MarketAction::list&&n("ttl")<=0)return int(MarketCode::invalid);
    if(r.action==MarketAction::buy||r.action==MarketAction::list){r.item=n("instanceId");r.qty=int(n("qty"));r.unit_price=int(n("unitPrice"));}
    if(r.action==MarketAction::list)r.ttl=n("ttl");else{r.listing=n("listingId");r.listing_revision=n("listingRevision");}
    auto& p=world_.player();r.serial=world_.market().next_serial(world_.owner(p));r.inventory_revision=n("expectedRevision");
    return int(world_.market_request(p,r,[this](auto id){return inactive_wallet(id);}).code);
}
int WorldBridge::inventory_action(String name,Dictionary data){
    if(!started_||!roster_.current())return int(Code::invalid_owner);
    const char* actions[]={"move","split","equip","unequip","use","bank_deposit","bank_withdraw"};int a=-1;
    for(int i=0;i<7;i++)if(name==actions[i])a=i;
    if(a<0)return int(Code::unavailable);
    for(const char*k:{"instanceId","expectedRevision","fromSlot","toSlot","qty","fromZone","toZone"})if(!data.has(k))return int(Code::invalid_slot);
    auto& p=world_.player();auto id=world_.owner(p);Request r;
    r.action=Action(a);r.item=int64_t(data["instanceId"]);r.expected_revision=int64_t(data["expectedRevision"]);
    r.serial=world_.gear().next_serial(id);r.qty=int(data["qty"]);r.from=slot_index(data["fromSlot"]);r.to=slot_index(data["toSlot"]);
    auto*item=world_.gear().item(r.item);if(!item||item->owner!=id)return int(Code::invalid_item);
    if(item->location==Location::escrow||String(data["fromZone"])!=(item->location==Location::bag?"bag":item->location==Location::bank?"bank":"equipped"))return int(Code::invalid_slot);
    if((a==5&&String(data["toZone"])!="bank")||(a==6&&String(data["toZone"])!="bag"))return int(Code::invalid_slot);
    return int(world_.item_request(p,r).code);
}
}
