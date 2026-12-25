#include "../../native/combat/battle.hpp"
#include "../../native/combat/classes.hpp"
#include <algorithm>
#include <cassert>
#include <iostream>
using namespace mmo::combat;
namespace {
struct Ruleset final:Rules{
    const AbilityDef* ability(SkillId id)const override{
        if(auto*d=class_ability(id))return d;
        static const AbilityDef attack{9901,255,1,TargetMode::enemy,200,0,1,0,20,1,0,10000,0};
        static const AbilityDef dot{9902,255,1,TargetMode::enemy,200,0,1,0,80,1,0,0,0,EffectKind::dot,50,10000};
        static const AbilityDef root{9903,255,1,TargetMode::enemy,200,0,1,0,80,1,0,0,0,EffectKind::root,50};
        if(id==9901)return &attack;
        if(id==9902)return &dot;
        if(id==9903)return &root;
        return nullptr;
    }
    bool permission(const FighterView&a,const FighterView&b,bool friendly)const override{
        return friendly?(a.party&&a.party==b.party):(a.party!=b.party);
    }
    bool los(const FighterView&,const FighterView&)const override{return true;}
};
struct Actor {
    int hp=200,energy=100;
    FighterView v{};
    Actor(Kind kind,uint32_t id,uint8_t job,int level=25,int health=200){
        hp=health;v.ref={kind,id,1};v.job=job;v.level=level;v.hp=&hp;v.resource=&energy;
        v.max_hp=200;v.max_resource=100;v.base_damage=25;v.x_centi=kind==Kind::creature?100:0;
        v.party=kind==Kind::creature?0:1;
    }
    bool cast(Battle& b,SkillId id,Ref target,uint64_t serial=1){
        return b.submit({v.ref,target,serial,CommandKind::Cast,id})==SubmitCode::queued;
    }
};
bool effect(const Battle& b,Ref ref,EffectKind k){
    auto s=b.view(ref);
    return std::any_of(s.effects.begin(),s.effects.end(),[&](const auto&e){return e.kind==k;});
}
void defenses(){
    Ruleset rules;
    Actor tank(Kind::npc,4,0),ranger(Kind::player,1,1),mage(Kind::npc,5,2);
    Actor foe(Kind::creature,11,255),other(Kind::creature,12,255);
    std::vector<FighterView> units={tank.v,ranger.v,mage.v,foe.v,other.v};
    Battle b;
    assert(tank.cast(b,105,ranger.v.ref)&&foe.cast(b,9902,ranger.v.ref));
    assert(b.step(1,units,rules)&&effect(b,ranger.v.ref,EffectKind::guard)&&effect(b,ranger.v.ref,EffectKind::dot));
    assert(ranger.cast(b,205,ranger.v.ref));
    assert(b.step(2,units,rules)&&effect(b,ranger.v.ref,EffectKind::guard_once));
    auto saved=b.checkpoint();Battle restored;
    assert(restored.restore(saved,units,rules)&&restored.checkpoint()==saved);
    // Restoration is authoritative; continue restored instance only (same HP pointers).
    assert(other.cast(restored,9903,ranger.v.ref));
    assert(restored.step(3,units,rules)&&effect(restored,ranger.v.ref,EffectKind::root));
    assert(mage.cast(restored,305,ranger.v.ref));
    for(int tick=4;tick<=9;tick++)assert(restored.step(tick,units,rules));
    assert(!effect(restored,ranger.v.ref,EffectKind::root)&&effect(restored,ranger.v.ref,EffectKind::dot));
    assert(effect(restored,ranger.v.ref,EffectKind::guard_once));
    assert(restored.step(10,units,rules));
    // The periodic hit on tick 11 is reduced by the guard, but keeps dodge.
    assert(restored.step(11,units,rules)&&ranger.hp==180&&effect(restored,ranger.v.ref,EffectKind::guard_once));
    assert(foe.cast(restored,9901,ranger.v.ref,2)&&other.cast(restored,9901,ranger.v.ref,2));
    std::reverse(units.begin(),units.end());
    assert(restored.step(12,units,rules));
    assert(ranger.hp==148&&!effect(restored,ranger.v.ref,EffectKind::guard_once));
    int hit=0,spent=0;for(auto&e:restored.events()){
        if(e.kind==EventKind::hit&&e.target==ranger.v.ref)hit+=e.amount;
        if(e.kind==EventKind::status&&e.effect==EffectKind::guard_once&&e.ability==205)spent++;
    }
    assert(hit==32&&spent==1);
    // Locked/wrong class requests do not spend a unit's resource.
    Actor novice(Kind::player,2,1,24);
    std::vector<FighterView> v={novice.v};Battle locked;
    assert(novice.cast(locked,205,novice.v.ref)&&locked.step(1,v,rules)&&novice.energy==100);
    assert(locked.events().back().reason==RejectReason::level);
}
int execute(int hp,Kind src){
    Ruleset rules;Actor blade(src,1,3,10),enemy(Kind::creature,50,255,10,hp);
    Battle b;std::vector<FighterView> units={enemy.v,blade.v};
    assert(blade.cast(b,404,enemy.v.ref));for(int tick=1;tick<=8;tick++)assert(b.step(tick,units,rules));
    assert(blade.energy==82);return hp-enemy.hp;
}
void simultaneous(){
    Ruleset rules;Actor blade(Kind::player,1,3,10),other(Kind::npc,2,3,10),enemy(Kind::creature,51,255,10,90);
    // 404 due eight; sweep due eight from tick two. Sweep sends the enemy
    // below the execute threshold, but only after both pre-impact calculations.
    Battle b;std::vector<FighterView> units={blade.v,other.v,enemy.v};
    assert(blade.cast(b,404,enemy.v.ref)&&b.step(1,units,rules));
    assert(other.cast(b,401,enemy.v.ref));
    for(int tick=2;tick<=8;tick++)assert(b.step(tick,units,rules));
    assert(enemy.hp==17); // 30+43, no retroactive execute boost
}
}
int main(){
    defenses();simultaneous();
    assert(execute(70,Kind::player)==57&&execute(70,Kind::npc)==57);
    assert(execute(71,Kind::player)==30&&execute(71,Kind::npc)==30);
    std::cout<<"PASS cover, cleanse, one-hit guard, DOT/restore with concurrent attacks, level gate, execute threshold and player/NPC equality\n";
}
