#include "../../native/core/world.hpp"
#include <cassert>
#include <algorithm>
#include <iostream>
#include <set>
using namespace mmo;
using namespace mmo::combat;
namespace {
const FighterRead* get(const std::vector<FighterRead>&v,Ref r){for(auto&a:v)if(a.ref==r)return &a;return nullptr;}
struct Outcome {bool won=false,lost=false;int hits=0,xp=0;uint64_t ticks=0;};
Outcome play(Job job,uint32_t seed){
    World w(0,seed);w.select(job);assert(w.use_profile(0,job));
    Ref enemy{};Vec goal{};double best=1e9;
    for(auto&u:w.fight_units())if(u.ref.kind==Kind::creature&&u.alive&&u.level<=4){
        auto path=w.terrain().path(w.player().pos,u.pos);
        if(!path.empty()&&distance(w.player().pos,u.pos)<best){best=distance(w.player().pos,u.pos);enemy=u.ref;goal=u.pos;}
    }
    assert(enemy&&w.go_to(goal));
    Outcome outcome;
    bool started=false;auto hero=w.player_ref();
    std::set<Ref> dead;
    for(int k=0;k<7000;k++){
        auto now=w.fight_units();auto*u=get(now,enemy);
        if(!u||!u->alive){outcome.won=true;break;}
        if(!started&&distance(w.player().pos,u->pos)<8&&w.combat_los(0,w.player().pos,u->pos)){
            started=w.select_at(u->pos);if(started)assert(w.toggle_auto());
        }
        if(started){
            auto view=w.fight_view(hero);
            if(!view.cast.active&&k%6==0){
                auto id=job==Job::warrior?101u:job==Job::ranger?201u:job==Job::mage?301u:401u;
                if((job==Job::warrior||job==Job::mage)&&w.player().hp<stats(w.player()).hp/2)
                    id=job==Job::warrior?102u:302u;
                w.cast_skill(id);
            }
        }
        w.tick();
        for(auto&v:w.fight_units())assert(v.hp>=0&&v.hp<=v.max_hp&&v.resource>=0&&v.resource<=v.max_resource);
        for(auto&e:w.fight_events()){
            if(e.kind==EventKind::hit&&e.amount>0&&(e.source==hero||e.target==hero))++outcome.hits;
            if(e.kind==EventKind::death){
                assert(dead.insert(e.target).second);
                if(e.target==hero)outcome.lost=true;
                if(e.target==enemy&&e.source==hero)outcome.won=true;
            }
        }
        if(outcome.lost||outcome.won)break;
    }
    outcome.xp=w.player().xp;outcome.ticks=w.tick_count();
    assert(outcome.hits>0&&(outcome.won||outcome.lost));
    if(outcome.won)assert(w.player().xp>0||w.player().level>1);
    return outcome;
}
}
int main(){
    for(int job=0;job<4;job++){
        int wins=0,losses=0,hits=0;uint64_t ticks=0;
        for(uint32_t n=0;n<5;n++){
            auto o=play(Job(job),52+n);
            wins+=o.won;losses+=o.lost;hits+=o.hits;ticks+=o.ticks;
            std::cout<<"class "<<job<<" case "<<n<<" wins="<<o.won<<" losses="<<o.lost<<" hits="<<o.hits<<" xp="<<o.xp<<" ticks="<<o.ticks<<std::endl;
        }
        assert(wins+losses>=5);
        std::cout<<"class "<<job<<": "<<wins<<"/"<<losses<<" win/loss, "<<hits<<" real hits, "<<ticks<<" ticks\n";
    }
    std::cout<<"20 automated native player class cases, actual terrain route, Battle commands and real outcomes; NOT 20 manual Godot UI fights.\n";
}
