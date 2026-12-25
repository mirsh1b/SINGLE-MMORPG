#include "../../native/core/world.hpp"
#include <cassert>
#include <algorithm>
#include <iostream>
#include <set>
#include <map>
using namespace mmo;
using namespace mmo::combat;
namespace {
const FighterRead* target(const std::vector<FighterRead>&v,Ref r){for(auto&a:v)if(a.ref==r)return &a;return nullptr;}
void validate(World&w,std::set<Ref>&deaths,int&hits,int&kills){
    for(auto&v:w.fight_units()){
        assert(v.hp>=0&&v.hp<=v.max_hp&&v.resource>=0&&v.resource<=v.max_resource);
        assert(v.alive==(v.hp>0));
        if(v.space==0)assert(w.terrain().clear(v.pos));
    }
    for(auto&e:w.fight_events()){
        if(e.kind==EventKind::hit){assert(e.amount>=0);if(e.amount)++hits;}
        if(e.kind==EventKind::death){assert(deaths.insert(e.target).second);if(e.target.kind==Kind::creature)++kills;}
    }
}
}
int main(){
    World w(8,52);assert(w.use_profile(0,Job::warrior));w.select(Job::warrior);
    // Actual path from the city to nearest viable low level creature, no
    // relocation and no mutation of monster HP by the test.
    auto units=w.fight_units();Ref foe{};Vec goal{};double best=1e9;
    for(auto&u:units)if(u.ref.kind==Kind::creature&&u.level<=3&&u.alive){
        auto path=w.terrain().path(w.player().pos,u.pos);
        if(!path.empty()&&distance(w.player().pos,u.pos)<best){best=distance(w.player().pos,u.pos);foe=u.ref;goal=u.pos;}
    }
    assert(foe&&w.go_to(goal));
    std::set<Ref> deaths;int hits=0,kills=0;uint64_t t=0;
    for(;t<5000;t++){
        w.tick();validate(w,deaths,hits,kills);
        auto state=w.fight_units();auto*u=target(state,foe);
        if(!u||!u->alive)break;
        if(distance(w.player().pos,u->pos)<6&&w.combat_los(0,w.player().pos,u->pos))break;
    }
    assert(t<5000);
    // Follow live target via genuine selection and auto/cast commands.
    bool selected=false;
    for(int k=0;k<2000&&w.player().hp>0;k++){
        auto state=w.fight_units();auto*u=target(state,foe);
        if(!u||!u->alive)break;
        if(!selected&&distance(w.player().pos,u->pos)<24){
            selected=w.select_at(u->pos);if(selected)assert(w.toggle_auto());
        }
        auto snap=w.fight_view(w.player_ref());
        if(selected&&!snap.cast.active&&k%15==0)w.cast_skill(101);
        w.tick();validate(w,deaths,hits,kills);
    }
    std::cout<<"World path + actual selected="<<selected<<", tick="<<w.tick_count()<<", player HP="<<w.player().hp
       <<", total hit events="<<hits<<", creature death events="<<kills<<", player progress="<<w.player().xp<<"\n";
    assert(selected&&hits>0&&kills>0);
    // Native shared/encounter/economy restore after real actions; all current
    // monster identities, actual positions and combat/brain timers preserved.
    auto shared=w.shared_checkpoint(),enc=w.encounter_checkpoint(),svc=w.service_checkpoint(),gear=items::encode(w.gear());
    World clone(8,52);assert(clone.use_profile(0,Job::warrior));clone.player()=w.player();
    assert(clone.restore_items(gear)&&clone.restore_arena(w.arena_checkpoint(),true));
    assert(clone.restore_shared(shared)&&clone.restore_services(svc)&&clone.restore_market(w.market_checkpoint()));
    assert(clone.restore_encounter(enc)&&clone.encounter_checkpoint()==enc);
    auto before=clone.encounter_checkpoint();
    assert(!clone.restore_encounter(enc+"BAD")&&clone.encounter_checkpoint()==before);
    for(int k=0;k<150;k++){w.tick();clone.tick();assert(w.encounter_checkpoint()==clone.encounter_checkpoint());assert(w.shared_checkpoint()==clone.shared_checkpoint());}
    std::cout<<"Encounter/shared/loot/AI checkpoint exact across 150 resumed World ticks.\n";
}
