// Full-size optional simulation. Run with tools/native_tests.py tests/combat/leveling_world.cpp.
#include "../../native/core/world.hpp"
#include "../../native/characters/residents.hpp"
#include "../../native/combat/classes.hpp"
#include <cassert>
#include <iostream>
using namespace mmo;
namespace {
struct Cohort {
    int count=0,xp=0,strolls=0,hits=0,levels=0;
};
int group(uint32_t id){
    auto pace=characters::leveling_routine(id).pace;
    return pace<=10?0:pace>=90?2:1;
}
}
int main(){
    World w(1999,52,true);assert(w.use_profile(0,Job::warrior));
    Cohort groups[3];
    for(int tick=0;tick<3000;++tick){
        w.tick();
        for(const auto& e:w.fight_events()){
            if(e.source.kind==combat::Kind::npc&&e.kind==combat::EventKind::hit&&e.amount>0)
                ++groups[group(e.source.id)].hits;
        }
        for(const auto& a:w.people())if(a.id>1&&a.intent==Intent::stroll&&a.hp>0&&distance(a.velocity,{})>.03)
            ++groups[group(a.id)].strolls;
    }
    for(const auto& a:w.people())if(a.id>1){
        auto& g=groups[group(a.id)];++g.count;g.xp+=a.xp;
        for(int i=1;i<a.level;i++)g.xp+=combat::xp_to_next(i);
        g.levels+=a.level>1;
    }
    for(auto g:groups){
        assert(g.count>0);
        std::cout<<g.count<<" residents, "<<g.xp<<" XP, "<<double(g.xp)/g.count
                 <<" XP per resident, "<<g.hits<<" hits, "<<g.strolls<<" strolling ticks, "
                 <<g.levels<<" leveled up\n";
    }
    // Compare real activity, including no-kill residents. No direct XP injection.
    auto slow=groups[0],fast=groups[2];
    assert(fast.hits*slow.count>slow.hits*fast.count);
    assert(fast.xp*slow.count>slow.xp*fast.count);
    assert(slow.strolls*fast.count>fast.strolls*slow.count);
}
