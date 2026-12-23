#include "../../native/core/world.hpp"
#include <algorithm>
#include <cassert>
#include <chrono>
#include <iostream>
#include <set>
#include <vector>
#include <sys/resource.h>
using namespace mmo;
using namespace mmo::combat;
using Clock=std::chrono::steady_clock;
int main(int argc,char**argv){
    int ticks=argc>1?std::stoi(argv[1]):10000;assert(ticks>0&&ticks<=100000);
    auto begin=Clock::now();
    World w(100,52);w.select(Job::warrior);assert(w.use_profile(0,Job::warrior));
    double startup=std::chrono::duration<double>(Clock::now()-begin).count();
    for(auto&a:w.people())assert(a.level==1&&a.xp==0);
    assert(w.people().size()==101&&w.wildlife().living().size()==57);
    std::vector<double> samples;samples.reserve(ticks);
    std::set<Ref> deaths;uint64_t hits=0,casts=0,players_dead=0,mobs_dead=0;
    for(int t=0;t<ticks;t++){
        auto start=Clock::now();w.tick();
        samples.push_back(std::chrono::duration<double,std::milli>(Clock::now()-start).count());
        for(auto&e:w.fight_events()){
            if(e.kind==EventKind::hit&&e.amount>0)++hits;
            if(e.kind==EventKind::cast_start)++casts;
            if(e.kind==EventKind::death){assert(deaths.insert(e.target).second);if(e.target.kind==Kind::creature)++mobs_dead;else ++players_dead;}
        }
        if(t%100==0)for(auto&f:w.fight_units()){
            assert(f.hp>=0&&f.hp<=f.max_hp&&f.resource>=0&&f.resource<=f.max_resource);
            if(f.space==0)assert(w.terrain().clear(f.pos));
        }
        if((t+1)%1000==0)std::cerr<<"actual World ticks "<<t+1<<"/"<<ticks<<", hits="<<hits<<", deaths="<<deaths.size()<<"\n";
    }
    double sum=0;int slow10=0,slow100=0;
    for(double ms:samples){sum+=ms;slow10+=ms>10.;slow100+=ms>100.;}
    std::sort(samples.begin(),samples.end());
    auto q=[&](double v){return samples[size_t((samples.size()-1)*v)];};
    rusage usage{};getrusage(RUSAGE_SELF,&usage);
    std::cout<<"100 NPC + 1 player + 57 creatures; all NPC born L1. "<<ticks<<" real ticks. Startup "<<startup<<" s.\n"
      <<"Native p50 "<<q(.50)<<" ms / p95 "<<q(.95)<<" / p99 "<<q(.99)<<" / max "<<samples.back()
      <<" / mean "<<sum/ticks<<"; >10ms "<<slow10<<", >100ms "<<slow100<<"; total "<<sum/1000<<"s; peak RSS "<<usage.ru_maxrss<<" KiB.\n"
      <<"Combat "<<hits<<" positive hits, "<<casts<<" casts, "<<mobs_dead<<" creature deaths, "<<players_dead<<" playerlike deaths.\n";
    int xp=0,levelups=0,actions=0;for(size_t i=1;i<w.people().size();i++){auto&a=w.people()[i];xp+=a.xp;levelups+=a.level>1;actions+=a.actions;}
    std::cout<<"Actual playerlike progression: "<<levelups<<" NPC above L1, "<<xp<<" current XP, "<<actions<<" action events. No artificial leveling.\n";
    auto shared=w.shared_checkpoint(),enc=w.encounter_checkpoint(),svc=w.service_checkpoint(),gear=items::encode(w.gear());
    World clone(100,52);clone.select(Job::warrior);assert(clone.use_profile(0,Job::warrior));clone.player()=w.player();
    assert(clone.restore_items(gear)&&clone.restore_shared(shared)&&clone.restore_services(svc)&&clone.restore_encounter(enc));
    assert(clone.shared_checkpoint()==shared&&clone.encounter_checkpoint()==enc);
    auto old=clone.encounter_checkpoint();
    assert(!clone.restore_encounter(enc+"garbage")&&clone.encounter_checkpoint()==old);
    auto bad=enc;auto pos=bad.find("SINGLE_ENCOUNTER 1");assert(pos==0);bad.replace(17,1,"9");
    assert(!clone.restore_encounter(bad)&&clone.encounter_checkpoint()==old);
    for(int k=0;k<200;k++){w.tick();clone.tick();assert(w.shared_checkpoint()==clone.shared_checkpoint()&&w.encounter_checkpoint()==clone.encounter_checkpoint());}
    std::cout<<"Real active-world save/restore exact after 200 continued ticks, shared "<<shared.size()<<" encounter "<<enc.size()<<" bytes.\n";
    // v1 is the unchanged pre-combat record structure, tested as fresh old
    // save; no invented current state. The new encounter initializes only
    // for a valid entirely-alive legacy world.
    World legacy(8,52);auto old_shared=legacy.shared_checkpoint();old_shared.replace(14,1,"1");
    assert(old_shared.rfind("SINGLE_SHARED 1",0)==0);
    World migrated(8,52);assert(migrated.restore_shared(old_shared)&&migrated.restore_encounter(""));
    migrated.tick();assert(migrated.tick_count()==1);
    std::cout<<"Legacy shared v1 precombat + blank encounter default migration PASS. No audio/render/FPS claim.\n";
}
