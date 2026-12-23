#include "world.hpp"
#include <algorithm>
namespace mmo {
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
    auto* inv=gear_.inventory(id);if(inv&&inv->job!=int(job))return false;
    if(!inv&&!gear_.create_owner(id,int(job)))return false;
    slot_=slot;sync_equipment(player());return true;
}
bool World::restore_items(std::string_view blob){
    items::Ledger next;if(blob.empty()||!items::decode(blob,next))return false;
    for(size_t i=1;i<people_.size();i++){
        auto&a=people_[i];auto inv=next.inventory(items::npc(a.id));
        if(!inv||inv->job!=int(a.job))return false;
    }
    for(const auto&[id,inv]:next.owners()){
        (void)inv;
        if(id<=items::profile_base&&(id<2||id>people_.size()))return false;
    }
    gear_=std::move(next);for(auto&a:people_)sync_equipment(a);return true;
}
items::Result World::item_request(Actor&a,const items::Request& r,bool battle){
    auto cap=stats(a);bool allow=false;
    const auto*item=gear_.item(r.item);auto*d=item?items::definition(item->definition):nullptr;
    if(d){
        auto f=d->family;
        allow=(f==items::Family::food&&(a.hp<cap.hp||a.energy<cap.energy))||
              (f==items::Family::hp_tonic&&a.hp<cap.hp)||(f==items::Family::mp_tonic&&a.energy<cap.energy);
    }
    auto result=gear_.request(owner(a),int(a.job),a.level,r,battle,allow&&a.hp>0);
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
