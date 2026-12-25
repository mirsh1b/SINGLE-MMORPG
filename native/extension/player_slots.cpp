#include "world_bridge.hpp"
#include "../core/layout_migration.hpp"
#include <sstream>
namespace godot {
namespace {
std::string bytes(const String& s){auto utf=s.utf8();return {utf.get_data(),size_t(utf.length())};}
String str(const std::string& s){return String::utf8(s.data(),int(s.size()));}
}
int* WorldBridge::inactive_wallet(mmo::items::OwnerId owner){
    if(owner<=mmo::items::profile_base||owner>mmo::items::profile_base+5)return nullptr;
    auto i=int(owner-mmo::items::profile_base-1);
    return i==roster_.active||!roster_.slots[i].occupied?nullptr:&roster_.slots[i].gold;
}
Array WorldBridge::character_slots()const{
    Array a;for(auto&s:roster_.slots){
        Dictionary d;d["occupied"]=s.occupied;d["name"]=str(s.name);d["job"]=int(s.job);d["level"]=s.level;a.append(d);
    }return a;
}
bool WorldBridge::create_slot(int slot,String name,int job){
    if(started_||job<0||job>3)return false;
    auto next=roster_;if(!next.create(slot,bytes(name),mmo::Job(job)))return false;
    auto id=mmo::items::profile(slot);
    if(!world_.gear().create_owner(id,job))return false;
    auto bonus=world_.gear().equipment_stats(id);
    next.slots[slot].gear_hp=bonus.hp;next.slots[slot].gear_mp=bonus.mp;roster_=std::move(next);return true;
}
bool WorldBridge::enter_slot(int slot){
    if(started_||slot<0||slot>=5||!roster_.slots[slot].occupied)return false;
    auto next=roster_;if(!next.select(slot))return false;
    auto staged=world_;auto a=staged.player();a.equipment=staged.gear().equipment_stats(mmo::items::profile(slot));a.pos=start_pos_;
    a.visiting_room=false;a.room_seat=-1;a.leave_room_at=0;a.next_room_visit=0;
    if(!next.restore(a,staged.terrain())||!staged.load_personal_wallet(pockets_[slot])||!staged.use_profile(slot,a.job))return false;
    staged.player()=a;if(!staged.migrate_bag(staged.player())||!next.capture(staged.player()))return false;
    pockets_[slot]=staged.personal_wallet();world_=std::move(staged);roster_=std::move(next);started_=true;accumulated_=0;pending_action_=false;return true;
}
bool WorldBridge::leave_slot(){
    if(!started_||!world_.leave_arena_profile()||!world_.profile_switch_allowed()||!roster_.capture(world_.arena_player_projection()))return false;
    pockets_[roster_.active]=world_.personal_wallet();
    world_.load_personal_wallet(pockets_[roster_.active]); // release any chair on logout
    world_.leave_combat_profile();world_.command({});started_=false;pending_action_=false;accumulated_=0;return true;
}
String WorldBridge::player_name()const{
    auto* slot=roster_.current();return slot?str(slot->name):String::utf8("Герой");
}
Dictionary WorldBridge::snapshot(){
    if(started_&&roster_.current()){
        if(!roster_.capture(world_.arena_player_projection()))return {};
        pockets_[roster_.active]=world_.personal_wallet();
    }
    Dictionary d;d["version"]=8;d["market"]=str(world_.market_checkpoint());d["arena"]=str(world_.arena_checkpoint());d["arena_player"]=str(world_.arena_player_checkpoint());d["encounter"]=str(world_.encounter_checkpoint());d["items"]=str(mmo::items::encode(world_.gear()));d["traits_version"]=1;d["roster"]=str(mmo::characters::encode(roster_));
    d["world"]=str(world_.shared_checkpoint());
    if(!started_&&roster_.current()){
        // A newly created mage may have different caps from the unopened world's default warrior.
        // Project the selected profile into the idle save without changing the live world.
        auto idle=world_;if(!idle.use_profile(roster_.active,roster_.current()->job)||!roster_.restore(idle.player(),idle.terrain())||!idle.load_personal_wallet(pockets_[roster_.active]))return {};
        d["arena_player"]=str(idle.arena_player_checkpoint());d["encounter"]=str(idle.encounter_checkpoint());d["services"]=str(idle.service_checkpoint());
    }else d["services"]=str(world_.service_checkpoint());
    Array wallets;for(const auto& w:pockets_)wallets.append(str(w));d["wallets"]=wallets;return d;
}
bool WorldBridge::restore_snapshot(Dictionary d){
    if(started_||!d.has("version")||(d["version"].get_type()!=Variant::INT&&d["version"].get_type()!=Variant::FLOAT)||(double(d["version"])!=1.&&double(d["version"])!=2.&&double(d["version"])!=3.&&double(d["version"])!=4.&&double(d["version"])!=5.&&double(d["version"])!=6.&&double(d["version"])!=7.&&double(d["version"])!=8.))return false;
    if(d.has("traits_version")&&((d["traits_version"].get_type()!=Variant::INT&&d["traits_version"].get_type()!=Variant::FLOAT)||double(d["traits_version"])!=1.))return false;
    for(const char* k:{"roster","world","services"})if(!d.has(k)||d[k].get_type()!=Variant::STRING)return false;
    if(!d.has("wallets")||d["wallets"].get_type()!=Variant::ARRAY)return false;
    Array wa=d["wallets"];if(wa.size()!=5)return false;
    auto roster=mmo::characters::Roster{};if(!mmo::characters::decode(bytes(d["roster"]),roster))return false;
    const auto world_blob=bytes(d["world"]);
    const bool old_layout=double(d["version"])<8.;size_t old_count=0;
    if(old_layout){
        std::istringstream input(world_blob);std::string prefix,token;int v=0;uint32_t seed=0;uint64_t t=0;
        if(!(input>>prefix>>v>>token>>seed)||prefix!="SINGLE_SHARED"||v<1||v>3||token!="SEED"||seed!=52||
            !(input>>token>>t)||token!="TICK"||!(input>>token>>old_count)||token!="NPCS"||(old_count!=8&&old_count!=100))return false;
    }else if(world_blob.rfind("SINGLE_SHARED 4\n",0)!=0)return false;
    mmo::World next(mmo::World::active_population,52,true);auto baseline=next.player().pos;
    if(old_layout){
        mmo::Terrain legacy(false);
        for(auto& sl:roster.slots)if(sl.occupied&&sl.pos&&!mmo::repair_layout_point(legacy,next.terrain(),*sl.pos))return false;
    }
    bool modern=double(d["version"])>=3.;
    if(modern&&(!d.has("items")||d["items"].get_type()!=Variant::STRING||!next.restore_items(bytes(d["items"]),old_count)))return false;
    for(int i=0;i<5;i++){
        const auto id=mmo::items::profile(i);const auto* inv=next.gear().inventory(id);auto& sl=roster.slots[i];
        if(!sl.occupied){if(inv)return false;continue;}
        if(!modern&&!inv){if(!next.gear().create_owner(id,int(sl.job)))return false;inv=next.gear().inventory(id);}
        if(!inv||inv->job!=int(sl.job))return false;
        auto bonus=next.gear().equipment_stats(id);
        if(modern&&(sl.gear_hp!=bonus.hp||sl.gear_mp!=bonus.mp))return false;
        sl.gear_hp=bonus.hp;sl.gear_mp=bonus.mp;
    }
    if(roster.current()&&!next.use_profile(roster.active,roster.current()->job))return false;
    bool arena=double(d["version"])>=6.;
    if(arena&&(!d.has("arena")||!d.has("arena_player")||d["arena"].get_type()!=Variant::STRING||d["arena_player"].get_type()!=Variant::STRING||!next.restore_arena(bytes(d["arena"]),false)))return false;
    if(!next.restore_shared(world_blob,old_layout))return false;
    if(roster.current()&&!roster.restore(next.player(),next.terrain()))return false;
    if(arena&&!next.restore_arena_player(bytes(d["arena_player"])))return false;
    std::array<std::string,5> personal;
    for(int i=0;i<5;i++){
        if(wa[i].get_type()!=Variant::STRING)return false;
        personal[i]=bytes(wa[i]);if(!roster.slots[i].occupied&&!personal[i].empty())return false;
        if(!next.load_personal_wallet(personal[i]))return false;
    }
    if(!next.restore_services(bytes(d["services"])))return false;
    if(double(d["version"])>=5.&&(!d.has("encounter")||d["encounter"].get_type()!=Variant::STRING||!next.restore_encounter(bytes(d["encounter"]))))return false;
    if(double(d["version"])>=7.){
        if(!d.has("market")||d["market"].get_type()!=Variant::STRING||String(d["market"]).is_empty()||!next.restore_market(bytes(d["market"])))return false;
    }else if(!next.restore_market({}))return false;
    if(arena){if(!next.arena_validate_restored())return false;next.arena_prepare();}else if(!next.arena_migrate_legacy_clock())return false;
    if(double(d["version"])<=3.&&!next.migrate_residents())return false;
    next.finish_layout_migration();
    world_=std::move(next);roster_=std::move(roster);pockets_=std::move(personal);start_pos_=baseline;
    return true;
}
}
