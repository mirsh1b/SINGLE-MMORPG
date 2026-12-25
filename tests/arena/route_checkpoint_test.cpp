#include "../../native/core/world.hpp"
#include <cassert>
#include <iostream>
using namespace mmo;
int main(){
    World w(8,52);assert(w.use_profile(0,Job::warrior));
    for(int t=0;t<20;t++)w.tick();
    auto blob=w.arena_checkpoint();
    assert(blob.rfind("SINGLE_ARENA_WORLD 3",0)==0&&blob.find("BOOKINGS 0\n")==std::string::npos);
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
    // Genuine previous world schema with original v2 queue and no report history.
    const std::string v2queue="SINGLE_ARENA 2 2 5 2 0 0\nR 2 1016 1 0 0\nR 3 984 0 1 0\n";
    const std::string v2="SINGLE_ARENA_WORLD 2\nQUEUE "+std::to_string(v2queue.size())+"\n"+v2queue+
        "\nBOOKINGS 0\nRETRY 0\nRECENT 2\nR 2 1 1 5 0 99 16 -16\nR 3 1 1 5 0 99 16 -16\nEND\n";
    arena::WorldAdapter old;assert(old.restore(v2,true));
    assert(old.rating(2).wins==1&&old.rating(3).losses==1&&old.checkpoint().find("REPORTS 0\n")!=std::string::npos);
    std::cout<<"ARENA ROUTING CHECKPOINT: ongoing real NPC bookings, 300 identical ticks, actual match and strict corruption/legacy PASS\n";
}
