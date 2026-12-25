#include "../../native/encounter/boss.hpp"
#include "../../native/core/world.hpp"
#include <cassert>
#include <algorithm>
#include <iostream>

using namespace mmo;
using namespace mmo::combat;
namespace boss=mmo::encounter::boss;
namespace {
FighterRead read(const World&w,Ref ref){
    for(auto&v:w.fight_units())if(v.ref==ref)return v;
    assert(false&&"missing actual creature");return {};
}
}
int main(){
    // World, not a bespoke battle loop. Set up a high-level hero in the
    // existing Ash island camp as a deterministic test fixture. No creature
    // HP, cooldown, timer or AI state is fabricated; actual gameplay commands
    // and fixed ticks then advance the encounter to the three phases.
    World world(0,52,false);
    world.select(Job::warrior);assert(world.use_profile(0,Job::warrior));
    world.player().level=100;world.player().xp=0;
    Ref boss_ref{};Vec p{};
    for(auto& c:world.wildlife().living()){
        if(!boss::is_sentinel(c.kind))continue;
        // Look for a clear attack position near the real spawned creature.
        for(Vec delta:std::vector<Vec>{{1.1,0},{-1.1,0},{0,1.1},{0,-1.1}}){
            auto pos=c.pos+delta;
            if(world.combat_clear(0,pos)&&world.combat_los(0,pos,c.pos)){
                p=pos;boss_ref={Kind::creature,c.id,1};break;
            }
        }
        if(boss_ref)break;
    }
    assert(boss_ref&&world.transfer_combat(world.player(),0,p,true));
    auto initial=read(world,boss_ref);assert(initial.alive&&initial.hp==initial.max_hp);
    assert(world.select_at(initial.pos));
    bool phase_one=false,phase_two=false,phase_three=false,roundtrip=false;
    int hits=0,cast_count=0,death_count=0,phase_target=1;
    for(int t=0;t<1200;t++){
        const auto me=world.player_ref();
        const auto foe=read(world,boss_ref);
        assert(world.player().hp>0);
        if(!foe.alive)break;
        const auto state=world.fight_view(boss_ref);
        const auto warning=boss::telegraph(boss_ref,state,world.tick_count());
        if(warning){
            phase_one|=warning.skill==boss::slam;
            phase_two|=warning.skill==boss::fracture;
            phase_three|=warning.skill==boss::eruption;
        }
        // Break each actual danger circle with normal movement. Do not select
        // another attack until one real telegraph from this phase is observed.
        if(warning&&distance(world.player().pos,foe.pos)<double(warning.radius_centi+30)/100.){
            auto away=world.player().pos-foe.pos;
            if(distance(away,{})<.1)away={1,0};
            world.command({away,false});
        }else{
            world.command({});
            bool ready=phase_target==1?phase_one:phase_target==2?phase_two:phase_three;
            const auto ps=world.fight_view(me);
            if(ready&&!warning&&!ps.cast.active&&t%15==0){
                if(distance(world.player().pos,foe.pos)>1.25){
                    world.go_to(foe.pos);
                }else if(world.select_at(foe.pos)){
                    world.cast_skill(101);
                }
            }
        }
        world.tick();
        if(warning&&warning.skill==boss::fracture&&!roundtrip&&!world.fight_view(boss_ref).dead&&
           boss::telegraph(boss_ref,world.fight_view(boss_ref),world.tick_count())){
            // Save/load midcast using the real world persistence methods.
            const auto saved=world.encounter_checkpoint();
            World clone(0,52,false);clone.player()=world.player();
            assert(clone.use_profile(0,Job::warrior));
            assert(clone.restore_items(items::encode(world.gear()))&&clone.restore_shared(world.shared_checkpoint())&&
                   clone.restore_services(world.service_checkpoint())&&clone.restore_encounter(saved));
            const auto restored=boss::telegraph(boss_ref,clone.fight_view(boss_ref),clone.tick_count());
            assert(restored&&restored.skill==warning.skill&&restored.finish_tick==warning.finish_tick);
            // Equal explicit stopping command in each copy; only one copy
            // performs the display read. Continue through the cast/impact.
            world.command({});clone.command({});
            for(int j=0;j<30;j++){
                world.tick();
                (void)boss::telegraph(boss_ref,world.fight_view(boss_ref),world.tick_count());
                clone.tick();
                assert(clone.encounter_checkpoint()==world.encounter_checkpoint());
                assert(clone.shared_checkpoint()==world.shared_checkpoint());
            }
            roundtrip=true;
        }
        const auto after=read(world,boss_ref);
        const auto phase=boss::phase(after.hp,after.max_hp);
        phase_target=phase==boss::Phase::armored?1:phase==boss::Phase::fractured?2:3;
        for(auto&e:world.fight_events()){
            if(e.source==boss_ref&&e.kind==EventKind::cast_start&&boss::phase_skill(e.ability))++cast_count;
            if(e.source==me&&e.target==boss_ref&&e.kind==EventKind::hit&&e.amount>0)++hits;
            if(e.target==boss_ref&&e.kind==EventKind::death)++death_count;
        }
        if(phase_three)break;
    }
    const auto final=read(world,boss_ref);
    std::cout<<"World sentinel id="<<boss_ref.id<<" hp "<<initial.hp<<"->"<<final.hp
             <<" ticks "<<world.tick_count()<<" player hits "<<hits<<" telegraphed casts "<<cast_count
             <<" phases "<<phase_one<<phase_two<<phase_three<<" save/load "<<roundtrip
             <<" deaths "<<death_count<<std::endl;
    assert(phase_one&&phase_two&&phase_three&&roundtrip&&hits>0&&cast_count>=3&&death_count<=1);
}
