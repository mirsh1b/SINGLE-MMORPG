#include "../../native/core/world.hpp"
#include <cassert>
#include <iostream>
using namespace mmo;
int main(){
    World w(8,52);assert(w.use_profile(0,Job::warrior));
    for(int t=0;t<20;t++)w.tick();
    auto blob=w.arena_checkpoint();
    assert(blob.rfind("SINGLE_ARENA_WORLD 2",0)==0&&blob.find("BOOKINGS 0\n")==std::string::npos);
    World copy=w;
    assert(copy.restore_arena(blob,true)&&copy.arena_checkpoint()==blob&&copy.arena_validate_restored());
    assert(!copy.restore_arena(blob+"corrupt",true)&&copy.arena_checkpoint()==blob);
    int matched=0;
    for(int t=0;t<300;t++){
        w.tick();copy.tick();
        assert(w.shared_checkpoint()==copy.shared_checkpoint());
        assert(w.encounter_checkpoint()==copy.encounter_checkpoint());
        assert(w.arena_checkpoint()==copy.arena_checkpoint());
        if(w.arena_checkpoint().find("M 1 ")!=std::string::npos)++matched;
    }
    assert(matched>0);
    // Old queue-only checkpoint accepted, without pretending old scheduling
    // history existed. It still preserves stable queue clocks.
    World legacy(8,52);
    arena::Queue q;q.tick(0,{},0);
    assert(legacy.restore_arena(q.checkpoint())&&legacy.arena_validate_restored());
    std::cout<<"ARENA ROUTING CHECKPOINT: ongoing real NPC bookings, 300 identical ticks, actual match and strict corruption/legacy PASS\n";
}
