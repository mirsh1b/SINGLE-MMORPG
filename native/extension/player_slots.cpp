#include "world_bridge.hpp"
namespace godot {
namespace {
std::string bytes(const String& s){auto utf=s.utf8();return {utf.get_data(),size_t(utf.length())};}
String str(const std::string& s){return String::utf8(s.data(),int(s.size()));}
}
Array WorldBridge::character_slots()const{
    Array a;for(auto&s:roster_.slots){
        Dictionary d;d["occupied"]=s.occupied;d["name"]=str(s.name);d["job"]=int(s.job);d["level"]=s.level;a.append(d);
    }return a;
}
bool WorldBridge::create_slot(int slot,String name,int job){
    if(started_||job<0||job>2)return false;
    return roster_.create(slot,bytes(name),mmo::Job(job));
}
bool WorldBridge::enter_slot(int slot){
    if(started_||slot<0||slot>=5||!roster_.slots[slot].occupied)return false;
    auto next=roster_;if(!next.select(slot))return false;
    auto a=world_.player();a.pos=start_pos_;a.visiting_room=false;a.room_seat=-1;a.leave_room_at=0;a.next_room_visit=0;
    if(!next.restore(a,world_.terrain())||!world_.load_personal_wallet(pockets_[slot]))return false;
    world_.player()=a;roster_=std::move(next);started_=true;accumulated_=0;pending_action_=false;return true;
}
bool WorldBridge::leave_slot(){
    if(!started_||!roster_.capture(world_.player()))return false;
    pockets_[roster_.active]=world_.personal_wallet();
    world_.load_personal_wallet(pockets_[roster_.active]); // release any chair on logout
    world_.command({});started_=false;pending_action_=false;accumulated_=0;return true;
}
String WorldBridge::player_name()const{
    auto* slot=roster_.current();return slot?str(slot->name):String::utf8("Герой");
}
Dictionary WorldBridge::snapshot(){
    if(started_&&roster_.current()){
        if(!roster_.capture(world_.player()))return {};
        pockets_[roster_.active]=world_.personal_wallet();
    }
    Dictionary d;d["version"]=2;d["traits_version"]=1;d["roster"]=str(mmo::characters::encode(roster_));
    d["world"]=str(world_.shared_checkpoint());
    if(!started_&&roster_.current()){
        // A newly created mage may have different caps from the unopened world's default warrior.
        // Project the selected profile into the idle save without changing the live world.
        auto idle=world_;if(!roster_.restore(idle.player(),idle.terrain())||!idle.load_personal_wallet(pockets_[roster_.active]))return {};
        d["services"]=str(idle.service_checkpoint());
    }else d["services"]=str(world_.service_checkpoint());
    Array wallets;for(const auto& w:pockets_)wallets.append(str(w));d["wallets"]=wallets;return d;
}
bool WorldBridge::restore_snapshot(Dictionary d){
    if(started_||!d.has("version")||(d["version"].get_type()!=Variant::INT&&d["version"].get_type()!=Variant::FLOAT)||(double(d["version"])!=1.&&double(d["version"])!=2.))return false;
    if(d.has("traits_version")&&((d["traits_version"].get_type()!=Variant::INT&&d["traits_version"].get_type()!=Variant::FLOAT)||double(d["traits_version"])!=1.))return false;
    for(const char* k:{"roster","world","services"})if(!d.has(k)||d[k].get_type()!=Variant::STRING)return false;
    if(!d.has("wallets")||d["wallets"].get_type()!=Variant::ARRAY)return false;
    Array wa=d["wallets"];if(wa.size()!=5)return false;
    auto roster=mmo::characters::Roster{};if(!mmo::characters::decode(bytes(d["roster"]),roster))return false;
    mmo::World next(mmo::World::active_population);auto baseline=next.player().pos;
    if(!next.restore_shared(bytes(d["world"]),double(d["version"])==1.))return false;
    if(roster.current()&&!roster.restore(next.player(),next.terrain()))return false;
    std::array<std::string,5> personal;
    for(int i=0;i<5;i++){
        if(wa[i].get_type()!=Variant::STRING)return false;
        personal[i]=bytes(wa[i]);if(!roster.slots[i].occupied&&!personal[i].empty())return false;
        if(!next.load_personal_wallet(personal[i]))return false;
    }
    if(!next.restore_services(bytes(d["services"])))return false;
    world_=std::move(next);roster_=std::move(roster);pockets_=std::move(personal);start_pos_=baseline;
    return true;
}
}
