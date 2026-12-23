#include "../../native/core/world.hpp"
#include <cassert>
#include <iostream>
#include <sstream>
using namespace mmo;
int main(){
    World old(8,52);assert(old.use_profile(0,Job::warrior));
    // Fixture of genuinely pre-arena shared v2 record layout: only actor
    // positions in overworld are allowed. Nonzero original spaces are rejected
    // rather than fabricating legacy records from a duel.
    for(int t=0;t<10;t++)old.tick();
    std::istringstream in(old.shared_checkpoint());std::ostringstream legacy;
    std::string line;
    while(std::getline(in,line)){
        if(line=="SINGLE_SHARED 3")line="SINGLE_SHARED 2";
        if(line.rfind("NPC ",0)==0){
            std::istringstream row(line);std::string prefix,rest;int id=0,job=0;uint32_t space=99;
            row>>prefix>>id>>job>>space;assert(space==0);std::getline(row,rest);
            line=prefix+" "+std::to_string(id)+" "+std::to_string(job)+rest;
        }
        legacy<<line<<'\n';
    }
    World upgraded(World::active_population,52);
    assert(upgraded.restore_shared(legacy.str(),true));
    assert(upgraded.people().size()==World::active_population+1&&upgraded.tick_count()==10);
    assert(upgraded.arena_migrate_legacy_clock());
    assert(upgraded.arena_validate_restored());
    assert(!upgraded.arena_migrate_legacy_clock());
    World same(World::active_population,52);
    assert(same.restore_arena(upgraded.arena_checkpoint()));
    assert(same.restore_shared(upgraded.shared_checkpoint()));
    assert(same.arena_validate_restored());
    std::cout<<"ARENA LEGACY CLOCK: pre-arena v2 layout 8->100 NPC, seeded saved tick, new Queue save reload PASS\n";
}
