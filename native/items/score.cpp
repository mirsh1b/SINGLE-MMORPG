#include "ledger.hpp"
namespace mmo::items {
namespace {
int score(const Item&item){
    auto*d=definition(item.definition);
    if(!d||d->slot==EquipSlot::none||!valid_item(item))return 0;
    const auto b=bonuses(item);
    // Grade and quality remain meaningful despite integer rounding on
    // low-tier stats. Crit/speed use basis points; round upward for a
    // small but real non-zero affix contribution. No actor level input.
    return d->grade*10+int(item.quality)*3*d->grade+
           b.damage*4+b.armor*3+b.hp+b.mp+(b.crit_bp+9)/10+(b.speed_bp+9)/10;
}
}
int Ledger::gear_score(OwnerId owner)const{
    int sum=0;
    if(const auto*inv=inventory(owner))for(auto id:inv->equipped)
        if(const auto*v=item(id))sum+=score(*v);
    return sum;
}
}
