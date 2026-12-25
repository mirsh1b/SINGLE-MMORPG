#include "world.hpp"
#include <algorithm>
#include "../items/compat.hpp"
namespace mmo {
bool World::migrate_bag(Actor& a){return items::migrate_legacy(gear_,ledger_,a,owner(a));}
bool World::migrate_residents(){for(size_t i=1;i<people_.size();i++)if(!migrate_bag(people_[i]))return false;return true;}
int World::bag_food(const Actor&a)const{return items::count_family(gear_,owner(a),items::Family::food);}
services::Result World::eat_bag(Actor&a,const services::Request&r){
    auto owner_id=owner(a);const auto*inv=gear_.inventory(owner_id);
    if(!inv)return {services::Code::unavailable};
    Actor staged=a;auto service_copy=ledger_;auto result=service_copy.consume_bag(staged,r,time_,bag_food(a));
    if(result.replay)return result;
    if(!result){ledger_=std::move(service_copy);return result;}
    for(size_t i=0;i<inv->bag.size();i++){
        const auto*item=gear_.item(inv->bag[i]);if(!item||items::definition(item->definition)->family!=items::Family::food)continue;
        items::Request use{items::Action::use,item->id,int(i),-1,1,gear_.next_serial(owner_id),inv->revision};
        if(!gear_.request(owner_id,int(a.job),a.level,use,false,true))return {services::Code::unavailable};
        a.hp=staged.hp;a.energy=staged.energy;ledger_=std::move(service_copy);return result;
    }
    return {services::Code::insufficient_stock};
}
Stats stats(const Actor& a){
    auto s=stats(a.job,a.level);s.hp+=a.equipment.hp;s.energy+=a.equipment.mp;
    s.damage+=a.equipment.damage;s.speed*=1.+double(a.equipment.speed_bp)/10000.;return s;
}
void World::sync_equipment(Actor& a){
    a.equipment=gear_.equipment_stats(owner(a));auto cap=stats(a);
    a.hp=std::min(a.hp,cap.hp);a.energy=std::min(a.energy,cap.energy);
}
bool World::use_profile(int slot,Job job){
    auto id=items::profile(slot);if(!id)return false;
    if(slot!=slot_&&!profile_switch_allowed())return false;
    auto* inv=gear_.inventory(id);if(inv&&inv->job!=int(job))return false;
    if(!inv&&!gear_.create_owner(id,int(job)))return false;
    if(slot!=slot_)leave_combat_profile();
    slot_=slot;sync_equipment(player());encounter_.activate_profile(*this);return true;
}
bool World::restore_items(std::string_view blob,size_t legacy_npcs){
    items::Ledger next;if(blob.empty()||!items::decode(blob,next))return false;
    if(legacy_npcs&&(!terrain_.starter_layout()||(legacy_npcs!=8&&legacy_npcs!=100)||people_.size()<=legacy_npcs))return false;
    for(size_t i=1;i<people_.size();i++){
        auto&a=people_[i];
        if(legacy_npcs&&i>legacy_npcs){
            const auto owner=items::npc(a.id);if(next.inventory(owner)||!next.create_owner(owner,int(a.job)))return false;
        }
        auto inv=next.inventory(items::npc(a.id));
        if(!inv||(inv->job!=int(a.job)&&
           !(a.job==Job::greatsword&&inv->job==int(Job::warrior))))return false;
    }
    for(const auto&[id,inv]:next.owners()){
        (void)inv;
        if(id<=items::profile_base&&(id<2||id>people_.size()))return false;
    }
    gear_=std::move(next);
    for(auto&a:people_){
        if(a.id!=1)a.job=Job(gear_.inventory(owner(a))->job);
        sync_equipment(a);
    }
    return true;
}
items::Result World::item_request(Actor&a,const items::Request& r,bool battle){
    auto cap=stats(a);bool allow=false;
    const auto*item=gear_.item(r.item);auto*d=item?items::definition(item->definition):nullptr;
    if(d){
        auto f=d->family;
        allow=(f==items::Family::food&&(a.hp<cap.hp||a.energy<cap.energy))||
              (f==items::Family::hp_tonic&&a.hp<cap.hp)||(f==items::Family::mp_tonic&&a.energy<cap.energy);
    }
    auto snap=fight_view(combat_ref(a));battle=battle||snap.in_combat_until>time_||snap.cast.active||bool(snap.auto_target);
    const bool bank=!battle&&a.hp>0&&combat_space(a)==0&&service_near(a)==1003&&station_open(1003);
    auto result=gear_.request(owner(a),int(a.job),a.level,r,battle,allow&&a.hp>0,bank);
    if(result&&!result.replay){
        sync_equipment(a);
        if(r.action==items::Action::use){
            if(result.consumed==items::Family::food){a.hp=std::min(cap.hp,a.hp+10);a.energy=std::min(cap.energy,a.energy+15);}
            if(result.consumed==items::Family::hp_tonic)a.hp=std::min(cap.hp,a.hp+25);
            if(result.consumed==items::Family::mp_tonic)a.energy=std::min(cap.energy,a.energy+30);
        }
    }
    return result;
}
}
