#include "../../native/items/loot.hpp"
#include <cassert>
#include <iostream>
using namespace mmo::items;
static DeathInput event(uint32_t id,uint32_t life,OwnerId owner,int level=1){
    DeathInput d;d.key={id,life};d.event_id=uint64_t(id)*100+life;d.tick=uint64_t(life)*10;
    d.killer=owner;d.level=level;d.x_centi=1000;d.y_centi=1000;return d;
}
int main(){
    auto a=profile(0),b=npc(4);
    Ledger inventory;assert(inventory.create_owner(a,0)&&inventory.create_owner(b,1));
    LootAuthority loot(52);
    DeathInput d;
    for(uint32_t id=1;id<1000;++id){d=event(id,1,a);auto r=loot.resolve(d);assert(r&&!r.replay);if(r.has_drop)break;}
    assert(loot.drop(d.key));
    const auto first=loot.drop(d.key)->spec;
    assert(loot.resolve(d).replay);
    auto modified=d;modified.killer=b;assert(loot.resolve(modified).code==LootCode::stale);
    modified=d;modified.space=1;assert(loot.resolve(modified).code==LootCode::invalid);
    modified=d;modified.victim_kind=2;assert(loot.resolve(modified).code==LootCode::invalid);
    modified=d;modified.key.life=0;assert(loot.resolve(modified).code==LootCode::invalid);
    assert(loot.claim(inventory,b,d.key,d.tick,1000,1000,0).code==LootCode::not_owner);
    assert(loot.claim(inventory,a,d.key,d.tick,1500,1000,0).code==LootCode::out_of_range);
    for(int i=0;i<30;++i)assert(inventory.grant(a,def_id(Family::ore,1),Quality::common,50));
    assert(loot.claim(inventory,a,d.key,d.tick,1000,1000,0).code==LootCode::full);
    assert(!loot.drop(d.key)->claimed);
    auto held=inventory.inventory(a)->bag.back();assert(inventory.transfer(a,b,held,50));
    auto claim=loot.claim(inventory,a,d.key,d.tick,1000,1000,0);
    assert(claim&&!claim.replay&&inventory.item(claim.item)->definition==first.definition&&inventory.item(claim.item)->qty==first.qty);
    auto prev=encode(inventory);
    auto dup=loot.claim(inventory,a,d.key,d.tick,1000,1000,0);assert(dup&&dup.replay&&dup.item==claim.item&&encode(inventory)==prev);
    auto state=encode_loot(loot);LootAuthority recovered(52);Ledger copied;
    assert(decode(prev,copied)&&decode_loot(state,recovered)&&encode_loot(recovered)==state);
    assert(recovered.resolve(d).replay&&recovered.claim(copied,a,d.key,d.tick,1000,1000,0).replay&&encode(copied)==prev);
    auto corrupt=state;corrupt.replace(corrupt.find("SINGLE_LOOT 2"),13,"SINGLE_LOOT 9");
    assert(!decode_loot(corrupt,recovered)&&encode_loot(recovered)==state);
    assert(!decode_loot(state+"TRAILER",recovered)&&encode_loot(recovered)==state);
    LootAuthority wrong_seed(77);assert(!decode_loot(state,wrong_seed));
    auto newer=event(d.key.victim,2,b,25);assert(recovered.resolve(newer));
    assert(recovered.resolve(d).code==LootCode::stale);
    recovered.expire(d.tick+3001);assert(!recovered.drop(d.key));
    assert(recovered.resolve(d).code==LootCode::stale);
    // Thousand-scale distribution by independent stable creature/life, no forced drops.
    LootAuthority sim(12345);int gear=0,mats=0,rare=0,master=0,greatswords=0;
    for(uint32_t id=1;id<=100000;++id){
        auto x=event(id,1,a,1);x.tick=uint64_t(id)*4000;
        auto r=sim.resolve(x);assert(r&&!r.replay);
        if(!r.has_drop)continue;
        auto* v=sim.drop(x.key);assert(v&&definition(v->spec.definition)->grade==1);
        auto* def=definition(v->spec.definition);
        if(def->slot!=EquipSlot::none){++gear;greatswords+=def->family==Family::greatsword;rare+=v->spec.quality==Quality::rare;master+=v->spec.quality==Quality::master;}
        else ++mats;
    }
    assert(gear>=300&&gear<=650&&mats>16000&&mats<20000&&rare>0&&greatswords>0);
    assert(grade_for_level(1)==1&&grade_for_level(10)==2&&grade_for_level(25)==3&&grade_for_level(40)==4&&grade_for_level(60)==5&&grade_for_level(80)==6&&grade_for_level(100)==6&&!grade_for_level(101));
    std::cout<<"loot highwater/replay/owner/range/full bag/save: PASS; normal 100000 kills gear="<<gear<<" materials="<<mats<<" rare="<<rare<<" greatswords="<<greatswords<<" master="<<master<<"\n";
}
