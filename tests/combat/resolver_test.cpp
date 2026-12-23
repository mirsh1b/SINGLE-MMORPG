#include "../../native/combat/battle.hpp"
#include "../../native/combat/classes.hpp"
#include <algorithm>
#include <cassert>
#include <iostream>
#include <map>
#include <set>
#include <tuple>
using namespace mmo::combat;
namespace {
struct FixtureRules:Rules{
    bool sight=true,allowed=true;
    const AbilityDef*ability(SkillId id)const override{
        if(auto*d=class_ability(id))return d;
        static const AbilityDef mob_skill{1001,255,1,TargetMode::enemy,200,0,1,4,50,5,0,14000,0,
            EffectKind::slow,15,2000,false,true};
        static const AbilityDef instant{1901,0,1,TargetMode::enemy,200,0,1,0,10,2,1000,10000,0};
        static const AbilityDef slow_cast{1902,0,1,TargetMode::enemy,200,0,1,5,50,1,1000,20000,0};
        static const AbilityDef interrupt{1903,1,1,TargetMode::enemy,500,0,1,1,20,1,1000,10000,0,EffectKind::interrupt};
        if(id==1001)return &mob_skill;
        if(id==1901)return &instant;
        if(id==1902)return &slow_cast;
        if(id==1903)return &interrupt;
        return nullptr;
    }
    bool permission(const FighterView&a,const FighterView&b,bool friendly)const override{
        return allowed&&(friendly?(a.party&&a.party==b.party):a.ref!=b.ref&&(!a.party||a.party!=b.party));
    }
    bool los(const FighterView&,const FighterView&)const override{return sight;}
};
struct Unit{
    FighterView v{};int hp=0,pool=0;
    explicit Unit(Ref r,uint8_t job,int level=1,int x=0,uint32_t space=0){
        constexpr int h[]={120,90,70},m[]={60,85,120},d[]={17,14,21},reach[]={130,460,520};
        v.ref=r;v.job=job;v.level=level;v.x_centi=x;v.space=space;
        v.max_hp=job<=2?h[job]+(level-1)*8:100+7*(level-1);
        v.max_resource=job<=2?m[job]+(level-1)*5:65;
        v.base_damage=job<=2?d[job]+(level-1)*2:12+2*(level-1);
        v.reach_centi=job<=2?reach[job]:150;
        if(auto*q=class_auto(job)){v.attack_ticks=q->interval_ticks;v.auto_windup=q->windup_ticks;v.auto_damage_bp=q->damage_bp;}
        hp=v.max_hp;pool=v.max_resource;v.hp=&hp;v.resource=&pool;
    }
};
std::vector<FighterView> views(Unit&a,Unit&b,bool reverse=false){return reverse?std::vector<FighterView>{b.v,a.v}:std::vector<FighterView>{a.v,b.v};}
bool send(Battle&battle,Ref s,Ref t,uint64_t serial,CommandKind kind,SkillId id=0){
    return battle.submit({s,t,serial,kind,id})==SubmitCode::queued;
}
bool event(const Battle&b,EventKind k,RejectReason reason=RejectReason::none){
    for(auto&e:b.events())if(e.kind==k&&(reason==RejectReason::none||e.reason==reason))return true;
    return false;
}
void arithmetic_cases(){
    FixtureRules rules;
    Unit a({Kind::player,1,1},0),b({Kind::creature,1,1},255,1,130);
    Battle fight;auto v=views(a,b);
    auto r=a.v.ref,t=b.v.ref;
    assert(send(fight,r,t,1,CommandKind::Select));
    assert(fight.submit({r,t,1,CommandKind::Select,0})==SubmitCode::replay);
    assert(send(fight,r,t,2,CommandKind::Cast,1901));
    int start_hp=b.hp,start_pool=a.pool;
    assert(fight.step(1,v,rules)&&b.hp<start_hp&&a.pool==start_pool-6&&event(fight,EventKind::hit));
    assert(send(fight,r,t,3,CommandKind::Cast,1901));
    start_hp=b.hp;start_pool=a.pool;
    assert(fight.step(2,v,rules)&&event(fight,EventKind::rejected,RejectReason::cooldown)&&b.hp==start_hp&&a.pool==start_pool);
    for(int tick=3;tick<=10;tick++)assert(fight.step(tick,v,rules));
    b.v.x_centi=201;v=views(a,b);
    assert(send(fight,r,t,4,CommandKind::Cast,1901));
    assert(fight.step(11,v,rules)&&event(fight,EventKind::rejected,RejectReason::out_of_range)&&a.pool==start_pool);
    b.v.x_centi=200;v=views(a,b);rules.sight=false;
    assert(send(fight,r,t,5,CommandKind::Cast,1901));
    assert(fight.step(12,v,rules)&&event(fight,EventKind::rejected,RejectReason::no_los)&&a.pool==start_pool);
    rules.sight=true;b.v.space=1;v=views(a,b);
    assert(send(fight,r,t,6,CommandKind::Cast,1901));
    assert(fight.step(13,v,rules)&&event(fight,EventKind::rejected,RejectReason::wrong_space)&&a.pool==start_pool);
    b.v.space=0;v=views(a,b);rules.allowed=false;
    assert(send(fight,r,t,7,CommandKind::Cast,1901));
    assert(fight.step(14,v,rules)&&event(fight,EventKind::rejected,RejectReason::forbidden)&&a.pool==start_pool);
    rules.allowed=true;a.pool=0;
    assert(send(fight,r,t,8,CommandKind::Cast,1901));
    assert(fight.step(15,v,rules)&&event(fight,EventKind::rejected,RejectReason::no_resource)&&a.pool==0);
    // Typed target same numeric id did not refer back to player.
    assert(a.hp==a.v.max_hp&&b.hp< b.v.max_hp);
}
void cast_cases(){
    FixtureRules rules;
    Unit a({Kind::npc,2,1},0),b({Kind::npc,3,1},1,1,140);
    Battle battle;auto v=views(a,b);
    assert(send(battle,a.v.ref,b.v.ref,1,CommandKind::Cast,1902));
    assert(battle.step(1,v,rules)&&battle.view(a.v.ref).cast.finish_tick==6);
    assert(b.hp==b.v.max_hp);
    for(int tick=2;tick<=4;tick++)assert(battle.step(tick,v,rules));
    assert(send(battle,b.v.ref,a.v.ref,1,CommandKind::Cast,1903));
    assert(battle.step(5,v,rules));
    auto saved=battle.checkpoint();
    Battle twin;
    Unit aa({Kind::npc,2,1},0),bb({Kind::npc,3,1},1,1,140);
    aa.hp=a.hp;aa.pool=a.pool;bb.hp=b.hp;bb.pool=b.pool;
    auto vv=views(aa,bb,true);
    assert(twin.restore(saved,vv,rules)&&twin.checkpoint()==saved);
    // Both casts due at tick 6: interrupt happens before damage.
    assert(battle.step(6,v,rules)&&twin.step(6,vv,rules));
    assert(b.hp==b.v.max_hp&&a.hp<a.v.max_hp&&event(battle,EventKind::cast_cancel,RejectReason::interrupted));
    assert(battle.checkpoint()==twin.checkpoint()&&aa.hp==a.hp&&bb.hp==b.hp);
    auto valid=twin.checkpoint();
    assert(!twin.restore(valid+"BAD",vv,rules)&&twin.checkpoint()==valid);
    assert(!twin.restore(valid.substr(0,valid.size()/2),vv,rules)&&twin.checkpoint()==valid);
    // Nonmobile cast cancelled if physical actor moves (resources not refunded).
    Unit c({Kind::player,2,1},0),d({Kind::creature,7,1},255,1,130);
    Battle move;auto m=views(c,d);
    assert(send(move,c.v.ref,d.v.ref,1,CommandKind::Cast,1902));assert(move.step(1,m,rules));
    c.v.moving=true;m=views(c,d);assert(move.step(2,m,rules)&&event(move,EventKind::cast_cancel,RejectReason::moving));
    assert(c.pool==c.v.max_resource-6&&d.hp==d.v.max_hp);

    // Simultaneous lethal auto attacks: symmetric death, exact one event per life.
    Unit x({Kind::player,1,1},0),y({Kind::npc,8,1},0,1,100);
    x.hp=y.hp=1;Battle both;auto w=views(x,y);
    assert(send(both,x.v.ref,y.v.ref,1,CommandKind::AutoOn)&&send(both,y.v.ref,x.v.ref,1,CommandKind::AutoOn));
    int deaths=0;
    for(int tick=1;tick<=20;tick++){
        assert(both.step(tick,w,rules));
        for(auto&e:both.events())if(e.kind==EventKind::death)++deaths;
    }
    assert(x.hp==0&&y.hp==0&&deaths==2);
    auto dead=both.checkpoint();Battle replay;
    assert(replay.restore(dead,w,rules));assert(replay.step(21,w,rules)&&!event(replay,EventKind::death));
    // Same life cannot resurrect by restoring a positive HP pointer.
    x.hp=1;assert(!replay.step(22,w,rules));x.hp=0;
    both.retire(x.v.ref);x.v.ref.life++;x.hp=x.v.max_hp;w=views(x,y);
    assert(both.step(21,w,rules));
}
uint64_t mix(uint64_t a){a^=a>>30;a*=0xbf58476d1ce4e5b9ull;a^=a>>27;a*=0x94d049bb133111ebull;return a^(a>>31);}
struct Result {uint64_t digest=1;uint64_t ticks=0;int death=0;int hp_a=0,hp_b=0;};
Result run_fight(uint32_t seed,bool reverse){
    bool arena=(seed&1);
    uint8_t job_a=uint8_t(seed%3),job_b=arena?uint8_t((seed/3)%3):255;
    int level=(seed%3==0)?1:(seed%3==1?5:10);
    uint32_t space=arena?seed+1:0;
    Unit a({Kind::npc,2,1},job_a,level,0,space);
    Unit b({arena?Kind::npc:Kind::creature,arena?3u:2u,1},job_b,level,100,space);
    FixtureRules rules;Battle battle;auto v=views(a,b,reverse);uint64_t sa=1,sb=1;
    auto auto_a=[&](){assert(send(battle,a.v.ref,b.v.ref,sa++,CommandKind::AutoOn));};
    auto auto_b=[&](){assert(send(battle,b.v.ref,a.v.ref,sb++,CommandKind::AutoOn));};
    if(reverse){auto_b();auto_a();}else{auto_a();auto_b();}
    Result result;std::set<Ref> dead;
    std::map<std::pair<Ref,SkillId>,uint64_t> cooldown;
    auto ai=[&](Unit&source,Unit&target,uint64_t&seq,uint64_t tick){
        auto snap=battle.view(source.v.ref);
        if(source.hp<=0||target.hp<=0||snap.cast.active||tick<snap.gcd_ready)return;
        // Deterministic fixture AI: data-defined legal class/mob choices,
        // never adjusts victim HP/MP itself.
        SkillId chosen=1001;
        if(auto* ids=class_skill_ids(source.v.job)){
            int idx=int(mix(seed+tick*47+source.v.ref.id*127)%4);
            chosen=(*ids)[idx];
        }
        const AbilityDef*d=rules.ability(chosen);
        if(!d||source.v.level<d->level)return;
        for(auto&c:snap.cooldowns)if(c.ability==chosen&&tick<c.ready)return;
        if(source.pool<(source.v.max_resource*d->cost_bp+9999)/10000)return;
        Ref t=d->target==TargetMode::self||d->target==TargetMode::friendly?source.v.ref:target.v.ref;
        assert(send(battle,source.v.ref,t,seq++,CommandKind::Cast,chosen));
    };
    uint64_t previous_event=0;
    for(uint64_t tick=1;tick<=1600;tick++){
        if(reverse){ai(b,a,sb,tick);ai(a,b,sa,tick);}else{ai(a,b,sa,tick);ai(b,a,sb,tick);}
        assert(battle.step(tick,v,rules));
        assert(a.hp>=0&&a.hp<=a.v.max_hp&&b.hp>=0&&b.hp<=b.v.max_hp);
        assert(a.pool>=0&&a.pool<=a.v.max_resource&&b.pool>=0&&b.pool<=b.v.max_resource);
        for(auto&e:battle.events()){
            assert(e.id>previous_event&&e.tick==tick);previous_event=e.id;
            if(e.kind==EventKind::death){assert(dead.insert(e.target).second);++result.death;}
            if(e.kind==EventKind::hit||e.kind==EventKind::heal)assert(e.amount>=0);
            if(e.kind==EventKind::cast_start&&e.ability){
                auto key=std::make_pair(e.source,e.ability);
                assert(tick>=cooldown[key]);const auto*d=rules.ability(e.ability);assert(d);
                cooldown[key]=tick+d->cooldown_ticks;
            }
            result.digest=mix(result.digest^e.id^(uint64_t(e.kind)<<16)^
                (uint64_t(e.source.id)<<32)^uint64_t(e.target.id)^(uint64_t(e.ability)<<24)^uint64_t(e.amount));
        }
        result.ticks=tick;
        if(a.hp==0||b.hp==0)break;
    }
    assert(result.death>=1&&result.death<=2);
    result.hp_a=a.hp;result.hp_b=b.hp;
    return result;
}
}
int main(){
    arithmetic_cases();cast_cases();
    int pve=0,arena=0;uint64_t total_ticks=0;
    for(uint32_t seed=1;seed<=1000;seed++){
        auto a=run_fight(seed,false),b=run_fight(seed,true);
        assert(std::tie(a.digest,a.ticks,a.death,a.hp_a,a.hp_b)==std::tie(b.digest,b.ticks,b.death,b.hp_a,b.hp_b));
        if(seed&1)++arena;else++pve;
        total_ticks+=a.ticks;
    }
    std::cout<<"Battle resolver PASS: "<<pve<<" PvE + "<<arena<<" separated arena-space fixture AI fights; duplicated reverse-order runs exact, "<<total_ticks<<" primary ticks. Resource/range/LOS/permission/CD/interrupt/save/death invariants PASS. Not full World/economy/arena matchmaking UI.\n";
}
