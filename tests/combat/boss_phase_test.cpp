#include "../../native/encounter/boss.hpp"
#include "../../native/combat/battle.hpp"
#include "../../native/combat/classes.hpp"
#include "../../native/core/world.hpp"
#include <cassert>
#include <algorithm>
#include <iostream>
#include <memory>

using namespace mmo;
using namespace mmo::combat;
namespace boss=mmo::encounter::boss;
namespace ai=mmo::combat::ai;
namespace {
constexpr Ref sentinel{Kind::creature,7001,1},player{Kind::player,1,1};
struct Ground final:ai::Ground {
    bool clear(uint32_t,ai::Point)const override{return true;}
    bool reachable(uint32_t,ai::Point,ai::Point)const override{return true;}
    bool protected_zone(uint32_t,ai::Point)const override{return false;}
};
struct Rules final:combat::Rules {
    const AbilityDef* ability(SkillId id)const override{
        if(auto*d=boss::ability(id))return d;
        if(auto*d=ai::monster_ability(id))return d;
        return class_ability(id);
    }
    bool permission(const FighterView& a,const FighterView& b,bool friendly)const override{
        return friendly==((a.ref.kind==Kind::creature)==(b.ref.kind==Kind::creature));
    }
    bool los(const FighterView&a,const FighterView&b)const override{
        return a.space==b.space&&a.ref.id!=99&&b.ref.id!=99; // one occluded participant
    }
    bool learned(const FighterView&a,const AbilityDef&d)const override{
        if(a.ref.kind!=Kind::creature)return class_skill_unlocked(a.job,a.level,d.id);
        return (a.ref==sentinel&&d.id==boss::guard)||
               (a.ref==sentinel&&boss::learned(boss::basalt_sentinel_species,*a.hp,a.max_hp,d.id));
    }
};
struct Body {
    int hp=1000,mp=1000;
    FighterView v{};
    Body(Ref r,int x,int y,int health=1000,uint32_t space=0):hp(health){
        v.ref=r;v.space=space;v.x_centi=x;v.y_centi=y;v.level=65;
        v.job=r.kind==Kind::creature?255:0;v.hp=&hp;v.resource=&mp;
        v.max_hp=1000;v.max_resource=1000;v.base_damage=100;
        v.reach_centi=130;v.attack_ticks=14;v.auto_windup=3;
    }
    Body(const Body&)=delete;
};
bool cast_event(const Battle& b,SkillId id,EventKind kind){
    return std::any_of(b.events().begin(),b.events().end(),[&](const Event&e){
        return e.kind==kind&&e.source==sentinel&&e.ability==id;
    });
}
bool hit(const Battle& b,SkillId id,Ref target){
    return std::any_of(b.events().begin(),b.events().end(),[&](const Event&e){
        return e.kind==EventKind::hit&&e.source==sentinel&&e.ability==id&&e.target==target&&e.amount>0;
    });
}
void phase_boundaries(){
    using P=boss::Phase;
    assert(boss::phase(0,1000)==P::inactive&&boss::phase(1,0)==P::inactive);
    assert(boss::phase(1001,1000)==P::inactive);
    assert(boss::phase(701,1000)==P::armored&&boss::phase(700,1000)==P::fractured);
    assert(boss::phase(351,1000)==P::fractured&&boss::phase(350,1000)==P::overheated);
    assert(boss::phase(1,1000)==P::overheated&&boss::phase(1000,1000)==P::armored);
    assert(boss::phase(1500000000,2000000000)==P::armored); // int32-safe comparison
    assert(boss::learned(6,1000,1000,boss::slam)&&!boss::learned(6,700,1000,boss::slam));
    assert(!boss::learned(7,350,1000,boss::eruption)&&!boss::learned(6,0,1000,boss::eruption));
    for(auto id:{boss::fracture,boss::eruption}){
        auto*d=boss::ability(id);assert(d&&d->id==id&&d->job==255&&d->target==TargetMode::enemy_area);
        assert(d->range_centi==0&&d->cast_ticks>=20&&d->interruptible&&!d->moving_cast&&d->max_targets==8);
    }
    assert(!boss::ability(boss::slam)&&!boss::ability(boss::guard)&&!boss::ability(1234));
}
void policy_scheduling(){
    Rules rules;Ground field;
    Body b(sentinel,1000,1000,700),p(player,1100,1000);
    ai::Unit u;u.fighter=b.v;u.home=u.den_center=ai::position(b.v);u.roam=500;u.den=0;u.species=6;
    ai::Unit target;target.fighter=p.v;
    u.state.selected=u.state.auto_target=player;
    ai::Brain brain;brain.owner=sentinel;brain.target=player;brain.phase=ai::Phase::fight;brain.guard_used=true;
    auto decide=[&](uint64_t t){
        std::vector<ai::Unit> units{u,target};ai::SenseIndex senses(units);
        return boss::mob_policy(brain,u,{t,52,senses,rules,field});
    };
    auto skill=[](const ai::Decision&d){for(auto&r:d.requests)if(r.kind==CommandKind::Cast)return r.ability;return SkillId(0);};
    assert(skill(decide(10))==boss::fracture);
    u.state.cooldowns={{boss::fracture,100}};assert(skill(decide(11))==0);
    b.hp=350;assert(skill(decide(12))==boss::eruption); // distinct CD, new actual phase
    u.state.cast={sentinel,boss::fracture,1,30,100,false,true};assert(skill(decide(13))==0);
    u.state.cast={};b.hp=1000;assert(skill(decide(14))==boss::slam);
    // Species and phase selection cannot alter the real borrowed resources.
    assert(b.hp==1000&&p.hp==1000&&brain.target==player);
}
void resolve_shockwave(){
    Rules rules;
    Body b(sentinel,1000,1000,700),inside({Kind::npc,2,1},1340,1000),dodge(player,1200,1000),
         wall({Kind::npc,99,1},1100,1000),other_space({Kind::npc,4,1},1000,1100,1000,1),
         ally({Kind::creature,7002,1},1000,1100);
    std::vector<FighterView> views{b.v,inside.v,dodge.v,wall.v,other_space.v,ally.v};
    Battle battle;
    assert(battle.submit({sentinel,sentinel,1,CommandKind::Cast,boss::eruption})==SubmitCode::queued);
    assert(battle.step(1,views,rules)&&cast_event(battle,boss::eruption,EventKind::rejected));
    assert(!boss::telegraph(sentinel,battle.view(sentinel),1));
    assert(battle.submit({sentinel,sentinel,2,CommandKind::Cast,boss::fracture})==SubmitCode::queued);
    assert(battle.step(2,views,rules)&&cast_event(battle,boss::fracture,EventKind::cast_start));
    auto warn=boss::telegraph(sentinel,battle.view(sentinel),2);
    assert(warn&&warn.radius_centi==340&&warn.finish_tick==24&&warn.cast_phase==boss::Phase::fractured);
    // The warning is reconstructed from a real in-flight saved cast.
    Battle replay;assert(replay.restore(battle.checkpoint(),views,rules));
    auto restored=boss::telegraph(sentinel,replay.view(sentinel),2);
    assert(restored&&restored.radius_centi==warn.radius_centi&&restored.finish_tick==warn.finish_tick);
    // Crossing HP phase does not resize or replace an accepted pending attack.
    b.hp=350;
    assert(boss::telegraph(sentinel,battle.view(sentinel),3).cast_phase==boss::Phase::fractured);
    for(uint64_t t=3;t<24;++t){
        assert(battle.step(t,views,rules));
        assert(inside.hp==1000&&dodge.hp==1000&&wall.hp==1000);
    }
    views[2].x_centi=1341; // 1 centi beyond exact impact radius
    assert(battle.step(24,views,rules));
    assert(hit(battle,boss::fracture,inside.v.ref)&&inside.hp==835);
    assert(!hit(battle,boss::fracture,dodge.v.ref)&&dodge.hp==1000&&wall.hp==1000&&other_space.hp==1000&&ally.hp==1000);
    assert(!boss::telegraph(sentinel,battle.view(sentinel),24));
    assert(battle.submit({sentinel,sentinel,2,CommandKind::Cast,boss::fracture})==SubmitCode::replay);
    // An eruption starts, but a real interrupt skill cancels it at impact.
    views[2].x_centi=1100;
    assert(battle.submit({sentinel,sentinel,3,CommandKind::Cast,boss::eruption})==SubmitCode::queued);
    assert(battle.step(25,views,rules)&&cast_event(battle,boss::eruption,EventKind::cast_start));
    assert(boss::telegraph(sentinel,battle.view(sentinel),25).radius_centi==390);
    assert(battle.submit({player,sentinel,1,CommandKind::Cast,104})==SubmitCode::queued);
    bool interrupted=false;
    for(uint64_t t=26;t<54;++t){
        assert(battle.step(t,views,rules));
        interrupted|=cast_event(battle,boss::eruption,EventKind::cast_cancel);
    }
    assert(interrupted);
    assert(!boss::telegraph(sentinel,battle.view(sentinel),53));
    assert(dodge.hp==1000); // interrupted, no eruption damage
    assert(inside.hp==835);
}
void target_cap(){
    Rules rules;Body b(sentinel,1000,1000,350);
    std::vector<std::unique_ptr<Body>> group;
    std::vector<FighterView> views{b.v};
    for(uint32_t i=2;i<14;i++){
        group.push_back(std::make_unique<Body>(Ref{Kind::npc,i,1},1100,1000));views.push_back(group.back()->v);
    }
    std::reverse(views.begin(),views.end()); // stable refs, not input ordering
    Battle battle;assert(battle.submit({sentinel,sentinel,1,CommandKind::Cast,boss::eruption})==SubmitCode::queued);
    for(uint64_t t=1;t<=29;t++)assert(battle.step(t,views,rules));
    for(size_t i=0;i<group.size();i++)assert(group[i]->hp==(i<8?775:1000));
}
}
int main(){
    phase_boundaries();policy_scheduling();resolve_shockwave();target_cap();
    std::cout<<"Boss phase native resolver: exact 70/35% boundaries, cooldown gating, checkpoint warning, unchanged midcast radius, dodge, LOS/space/allies, interrupt, deterministic 8-target cap.\n";
}
