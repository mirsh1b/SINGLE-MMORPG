#include "../../native/core/world.hpp"
#include "../../native/characters/roster.hpp"
#include <cassert>
#include <iostream>
using namespace mmo;
using namespace mmo::combat;
int main(){
    using namespace items;
    // Live world with a curated fourth-class resident and an independent player.
    World world(104,52,true);
    auto& p=world.player();world.select(Job::greatsword);
    assert(world.use_profile(0,Job::greatsword));
    auto own=world.owner(p);auto sword=world.gear().weapon_id(own);
    assert(sword&&world.gear().weapon(own)==Family::greatsword);
    assert(definition(world.gear().item(sword)->definition)->two_handed);
    assert(int(p.job)==3&&stats(p).damage>stats(Job::greatsword,1).damage);
    const auto& resident=world.people()[102];
    assert(resident.id==103&&resident.job==Job::greatsword);
    assert(world.gear().weapon(world.owner(resident))==Family::greatsword);
    for(int i=0;i<20;i++)world.tick();
    // Exact current-world native gear/shared/encounter checkpoint roundtrip,
    // new hero and resident do not mutate IDs or other class definitions.
    auto gear=encode(world.gear()), shared=world.shared_checkpoint(), battles=world.encounter_checkpoint();
    World copy(104,52,true);
    copy.select(Job::greatsword);
    assert(copy.restore_items(gear)&&copy.use_profile(0,Job::greatsword));
    copy.player()=world.player();
    assert(copy.restore_shared(shared)&&copy.restore_encounter(battles));
    assert(encode(copy.gear())==gear&&copy.shared_checkpoint()==shared&&copy.encounter_checkpoint()==battles);
    assert(copy.gear().weapon_id(own)==sword&&copy.people()[102].job==Job::greatsword);
    // A real level-I main-hand item changes the actual stat and cannot equip a shield.
    Ledger test;
    assert(test.create_owner(profile(1),3));
    auto off=test.grant(profile(1),def_id(Family::shield,1),Quality::common,1);
    auto inv=test.inventory(profile(1));assert(inv&&off&&!class_ok(*definition(def_id(Family::shield,1)),3,1));
    for(int g=1;g<=6;g++){
        auto*d=definition(def_id(Family::greatsword,g));assert(d&&d->two_handed&&d->required_class==3);
        assert(class_ok(*d,3,100)&&!class_ok(*d,0,100));
    }
    std::cout<<"PASS playable greatsword owner, fixed real NPC class 3, unique owned two-handed gear and current save/restore\n";
}
