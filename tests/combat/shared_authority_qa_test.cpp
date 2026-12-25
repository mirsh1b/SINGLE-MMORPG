#include "../../native/combat/battle.hpp"
#include "../../native/combat/classes.hpp"
#include <algorithm>
#include <array>
#include <cassert>
#include <iostream>
#include <string>
#include <tuple>
#include <vector>
using namespace mmo::combat;
namespace {
// This fixture deliberately substitutes the command producer, not the rules,
// stats, cooldowns, level, equipment policy, or spatial permission.
struct Rulebook final : Rules {
    bool sight=true,equipped=true;
    const AbilityDef* ability(SkillId id) const override { return class_ability(id); }
    bool permission(const FighterView&a,const FighterView&b,bool friendly) const override {
        return friendly ? a.party==b.party : a.party!=b.party;
    }
    bool los(const FighterView&,const FighterView&) const override { return sight; }
    bool equipment(const FighterView&,const AbilityDef&) const override { return equipped; }
    bool learned(const FighterView&v,const AbilityDef&d) const override {
        return class_skill_unlocked(v.job,v.level,d.id);
    }
};
struct Unit {
    FighterView v{};
    int hp=800,pool=100;
    Unit(Ref ref,uint8_t job,int x,uint32_t party) {
        v.ref=ref;v.job=job;v.level=10;v.x_centi=x;v.party=party;
        v.hp=&hp;v.resource=&pool;v.max_hp=1000;v.max_resource=100;
        v.base_damage=45;v.armor=12;v.reach_centi=130;v.stats_revision=1;
        if(const auto*a=class_auto(job)) {
            v.attack_ticks=a->interval_ticks;v.auto_windup=a->windup_ticks;v.auto_damage_bp=a->damage_bp;
        }
    }
    Unit(const Unit&)=delete;
};
struct Fight {
    Unit source,enemy,ally;
    Rulebook rules;
    Battle battle;
    Fight(Kind kind,uint8_t job):source({kind,kind==Kind::player?1u:2u,1},job,0,1),
        enemy({Kind::creature,1,1},255,100,2),ally({Kind::npc,5,1},0,75,1) {}
    std::vector<FighterView> views(bool reversed=false){
        std::vector<FighterView> v{source.v,enemy.v,ally.v};
        if(reversed)std::reverse(v.begin(),v.end());
        return v;
    }
    Ref target(const AbilityDef&d)const {
        return d.target==TargetMode::friendly?ally.v.ref:
            (d.target==TargetMode::self||d.target==TargetMode::party_area||
             (d.target==TargetMode::enemy_area&&d.range_centi==0))?source.v.ref:enemy.v.ref;
    }
    bool step(uint64_t tick,bool reverse=false){auto v=views(reverse);return battle.step(tick,v,rules);}
};
using Record=std::tuple<uint64_t,uint64_t,uint64_t,EventKind,Ref,Ref,SkillId,int,RejectReason,EffectKind>;
struct Result {
    std::vector<Record> trace;
    std::array<int,6> vitals{};
    int cast_starts=0,positive_hits=0,rejections=0,cast_cancels=0;
};
enum Mode {valid,resource,los,space,range,equipment,late_los,level};
void record(Fight&f,Result&out){
    const auto normal=[&](Ref r){return r==f.source.v.ref?Ref{Kind::player,1,1}:r;};
    for(const auto&e:f.battle.events()) {
        out.trace.emplace_back(e.id,e.tick,e.serial,e.kind,normal(e.source),normal(e.target),e.ability,e.amount,e.reason,e.effect);
        out.cast_starts+=e.kind==EventKind::cast_start;
        out.positive_hits+=e.kind==EventKind::hit&&e.amount>0;
        out.rejections+=e.kind==EventKind::rejected;
        out.cast_cancels+=e.kind==EventKind::cast_cancel;
    }
}
void same_exact(Fight&a,Fight&b) {
    assert(a.battle.checkpoint()==b.battle.checkpoint());
    assert(a.source.hp==b.source.hp&&a.source.pool==b.source.pool&&a.enemy.hp==b.enemy.hp&&
           a.enemy.pool==b.enemy.pool&&a.ally.hp==b.ally.hp&&a.ally.pool==b.ally.pool);
    const auto&x=a.battle.events();const auto&y=b.battle.events();assert(x.size()==y.size());
    for(size_t i=0;i<x.size();++i)assert(std::tie(x[i].id,x[i].tick,x[i].serial,x[i].kind,x[i].source,x[i].target,x[i].ability,x[i].amount,x[i].reason,x[i].effect)==
        std::tie(y[i].id,y[i].tick,y[i].serial,y[i].kind,y[i].source,y[i].target,y[i].ability,y[i].amount,y[i].reason,y[i].effect));
}
void configure(Fight&f,const AbilityDef&d,Mode mode) {
    f.source.v.level=std::max(10,d.level);
    if(mode==resource)f.source.pool=0;
    if(mode==los)f.rules.sight=false;
    if(mode==space)f.enemy.v.space=9;
    if(mode==range)f.enemy.v.x_centi=d.range_centi+1;
    if(mode==equipment)f.rules.equipped=false;
    if(mode==level)f.source.v.level=d.level-1;
}
Result run(Kind actor,const AbilityDef&d,Mode mode,bool reversed){
    Fight f(actor,d.job);configure(f,d,mode);
    const auto source=f.source.v.ref,target=f.target(d);
    const Request command{source,target,1,CommandKind::Cast,d.id};
    assert(f.battle.submit(command)==SubmitCode::queued);
    // Same serial with DIFFERENT payload, never a second command; restore
    // must remember the originally queued payload, not the latest attempt.
    const Request conflict{source,{},1,CommandKind::Cancel,0};
    assert(f.battle.submit(conflict)==SubmitCode::replay);
    auto queued=f.battle.checkpoint();
    Fight restored(actor,d.job);configure(restored,d,mode);
    assert(restored.battle.restore(queued,restored.views(!reversed),restored.rules));
    assert(restored.battle.submit(conflict)==SubmitCode::replay);
    Result out;
    for(uint64_t t=1;t<=uint64_t(d.cast_ticks)+20;++t){
        if(t==2&&mode==late_los){f.rules.sight=false;restored.rules.sight=false;}
        assert(f.step(t,reversed)&&restored.step(t,!reversed));same_exact(f,restored);record(f,out);
        if(t==1){
            // Retry committed accepted OR rejected command after a round trip.
            auto snap=restored.battle.checkpoint();
            assert(restored.battle.restore(snap,restored.views(!reversed),restored.rules));
            assert(restored.battle.submit(command)==SubmitCode::replay);
            assert(f.battle.submit(command)==SubmitCode::replay);
            assert(!restored.battle.restore(snap+"INVALID",restored.views(reversed),restored.rules));
            assert(restored.battle.checkpoint()==snap);
        }
    }
    out.vitals={f.source.hp,f.source.pool,f.enemy.hp,f.enemy.pool,f.ally.hp,f.ally.pool};
    if(mode==valid){
        assert(out.cast_starts==1&&out.rejections==0&&out.cast_cancels==0);
        assert(f.source.pool==100-(d.cost_bp+99)/100);
        if(d.damage_bp>0)assert(out.positive_hits>=1);
    }else if(mode==late_los){
        assert(out.cast_starts==1&&out.cast_cancels==1&&out.positive_hits==0&&out.rejections==0);
        assert(f.enemy.hp==800);
    }else{
        assert(out.cast_starts==0&&out.positive_hits==0&&out.rejections==1);
        assert(f.source.pool==(mode==resource?0:100)&&f.enemy.hp==800);
        const auto reason=std::get<8>(out.trace.front());
        const auto expected=mode==resource?RejectReason::no_resource:mode==los?RejectReason::no_los:
            mode==space?RejectReason::wrong_space:mode==range?RejectReason::out_of_range:
            mode==equipment?RejectReason::bad_equipment:RejectReason::level;
        assert(reason==expected);
    }
    return out;
}
void parity(const AbilityDef&d,Mode m){
    const auto a=run(Kind::player,d,m,false),b=run(Kind::npc,d,m,true);
    assert(a.trace==b.trace&&a.vitals==b.vitals);
}
} // namespace
int main(int argc,char**argv){
    const bool require_four=argc==2&&std::string(argv[1])=="--require-fourth";
    const std::array<std::array<SkillId,4>,4> stable{{{{101,102,103,104}},{{201,202,203,204}},{{301,302,303,304}},{{401,402,403,404}}}};
    int cases=0,classes=0;
    for(uint8_t job=0;job<4;++job){
        auto*ids=class_skill_ids(job);
        if(!ids){assert(job==3&&!require_four);continue;}
        assert(ids->size()>=stable[job].size()&&std::equal(stable[job].begin(),stable[job].end(),ids->begin())&&class_auto(job));
        if(require_four){assert(ids->size()==5&&(*ids)[4]==SkillId((job+1)*100+5));}
        ++classes;
        for(auto id:*ids){
            const auto*d=class_ability(id);assert(d&&d->job==job);
            parity(*d,valid);++cases;
            if(d->level>1){parity(*d,level);++cases;}
            if(d->target==TargetMode::enemy&&d->damage_bp>0){
                for(auto mode:{resource,los,space,range,equipment}){
                    if(mode==resource&&!d->cost_bp)continue;
                    parity(*d,mode);++cases;
                }
                if(d->cast_ticks>0){parity(*d,late_los);++cases;}
            }
        }
    }
    assert(classes>=3);if(require_four)assert(classes==4);
    std::cout<<"Shared native authority: "<<classes<<" classes, "<<cases
        <<" mirrored player/NPC scenarios; exact typed event trace and vitals, reverse-order, duplicate serial, queued/committed restore and rejected corrupt restore PASS.\n";
}
