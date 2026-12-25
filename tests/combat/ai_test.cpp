#include "../../native/combat/ai_internal.hpp"
#include "../../native/combat/battle.hpp"
#include "../../native/combat/classes.hpp"
#include <cassert>
#include <cmath>
#include <iostream>
#include <map>
#include <set>
#include <tuple>
using namespace mmo::combat;
using namespace mmo::combat::ai;
struct Field final:Ground {
    bool wall=false;bool sanctuary=false;
    bool clear(uint32_t,Point p)const override{
        return p.x>=0&&p.x<=3600&&p.y>=0&&p.y<=2800&&
            !(wall&&p.x>=1500&&p.x<=1600&&p.y>=700&&p.y<=1700);
    }
    bool reachable(uint32_t space,Point a,Point b)const override{
        if(!clear(space,a)||!clear(space,b))return false;
        int n=std::max(1,int(distance(a,b)/15));
        for(int i=1;i<=n;i++)if(!clear(space,{a.x+(b.x-a.x)*i/n,a.y+(b.y-a.y)*i/n}))return false;
        return true;
    }
    bool protected_zone(uint32_t,Point p)const override{return sanctuary&&p.x>=2700;}
};
struct GameRules final:Rules {
    const Field& ground;explicit GameRules(const Field& f):ground(f){}
    const AbilityDef* ability(SkillId id)const override{
        if(auto*a=monster_ability(id))return a;
        return class_ability(id);
    }
    bool permission(const FighterView&a,const FighterView&b,bool friendly)const override{
        if(a.space||b.space)return a.space==b.space&&((a.ref==b.ref)==friendly);
        bool allied=(a.ref.kind==Kind::creature)==(b.ref.kind==Kind::creature);
        return friendly?allied:!allied&&!ground.protected_zone(a.space,position(a))&&!ground.protected_zone(b.space,position(b));
    }
    bool los(const FighterView&a,const FighterView&b)const override{
        return a.space==b.space&&ground.reachable(a.space,position(a),position(b));
    }
};
struct Body {
    int hp=100,res=100;Unit u{};Brain ai{};
    Body(Ref id,Point pos,int level,int job,int kind=-1){
        auto& f=u.fighter;f.ref=id;f.x_centi=pos.x;f.y_centi=pos.y;f.level=level;f.job=uint8_t(job);
        f.hp=&hp;f.resource=&res;f.max_resource=100;u.species=kind;u.home=u.den_center=pos;u.den=0;u.roam=600;
        if(kind>=0){auto& m=profile(kind);f.max_hp=monster_hp(kind,level);f.base_damage=monster_damage(level);
            f.armor=monster_armor(kind,level);f.reach_centi=m.reach;f.attack_ticks=m.auto_period;
            f.auto_windup=m.auto_windup;f.auto_damage_bp=m.auto_damage_bp;u.speed=m.speed;}
        else {
            const int h[]={110,82,63},step[]={380,460,400},d[]={15,12,19},reach[]={130,460,520};
            const int hL[]={10,8,7},dL[]={2,2,3};f.max_hp=h[job]+hL[job]*level;f.base_damage=d[job]+dL[job]*level;
            f.reach_centi=reach[job];u.speed=step[job];
            if(auto*a=class_auto(uint8_t(job))){f.attack_ticks=a->interval_ticks;f.auto_windup=a->windup_ticks;f.auto_damage_bp=a->damage_bp;}
            if(auto* ids=class_skill_ids(uint8_t(job)))for(auto id:*ids)if(class_skill_unlocked(uint8_t(job),level,id))u.skills.push_back(id);
        }
        hp=f.max_hp;u.available_for_farm=true;u.phase=Phase::patrol;
    }
    Body(const Body&)=delete;Body& operator=(const Body&)=delete;
};
void snapshot(Body&b,const Battle&battle){
    b.u.state=battle.view(b.u.fighter.ref);
    b.u.phase=b.ai.phase;b.u.desired_target=b.ai.target;b.u.assist_leader=b.ai.assist_leader;
}
void move(Body&b,const Decision&d,const Field&g,Point recovery={3000,1200}){
    auto&f=b.u.fighter;Point from=position(f),goal=d.goal;
    bool movement=d.move==MoveMode::seek||d.move==MoveMode::evade||d.move==MoveMode::return_home||d.move==MoveMode::recover;
    if(d.move==MoveMode::recover)goal=recovery;
    f.moving=false;
    if(!movement||b.hp<=0)return;
    double dist=distance(from,goal);if(dist<.5)return;
    double step=std::min(dist,double(std::max(0,d.speed))/10.);
    Point next{int32_t(std::lround(from.x+(goal.x-from.x)*step/dist)),int32_t(std::lround(from.y+(goal.y-from.y)*step/dist))};
    if(g.reachable(f.space,from,next)){f.x_centi=next.x;f.y_centi=next.y;f.moving=next!=from;}
    assert(distance(from,position(f))<=step+1.5);
}
void policy_checks(){
    Field field;GameRules rules(field);
    auto mobref=Ref{Kind::creature,400,1},npcref=Ref{Kind::npc,2,1};
    Body wolf(mobref,{1400,1200},4,255,0), npc(npcref,{1700,1200},4,0);
    // Initial nearby eligible target causes a deterministic alert then pursuit.
    std::vector<Unit> units{wolf.u,npc.u};SenseIndex s(units);
    Context c{10,52,s,rules,field};auto first=mob_policy(wolf.ai,wolf.u,c);
    assert(wolf.ai.target==npcref&&wolf.ai.phase==Phase::alert&&first.move==MoveMode::hold);
    c.tick=14;auto chased=mob_policy(wolf.ai,wolf.u,c);
    assert((chased.move==MoveMode::seek||chased.move==MoveMode::hold)&&!chased.requests.empty());
    // Actual damage can wake a neutral boar, never merely proximity.
    Body boar({Kind::creature,401,1},{1400,1200},4,255,1);
    units={boar.u,npc.u};SenseIndex bs(units);Context bc{20,52,bs,rules,field};
    assert(mob_policy(boar.ai,boar.u,bc).move==MoveMode::patrol&&!boar.ai.target);
    Event hit;hit.id=1;hit.tick=21;hit.source=npcref;hit.target=boar.u.fighter.ref;hit.kind=EventKind::hit;hit.amount=17;
    observe_events(boar.ai,boar.u.fighter.ref,{hit},21);observe_events(boar.ai,boar.u.fighter.ref,{hit},21);
    assert(boar.ai.threat.size()==1&&boar.ai.threat[0].value==17);
    bc.tick=21;mob_policy(boar.ai,boar.u,bc);assert(boar.ai.target==npcref);
    // No target through a wall; stale target beyond real leash returns home.
    field.wall=true;Body hidden({Kind::creature,402,1},{1400,1200},4,255,0);
    units={hidden.u,npc.u};SenseIndex hs(units);Context hc{30,52,hs,rules,field};
    mob_policy(hidden.ai,hidden.u,hc);hc.tick=35;mob_policy(hidden.ai,hidden.u,hc);assert(!hidden.ai.target);
    field.wall=false;npc.u.fighter.x_centi=3300;units={wolf.u,npc.u};SenseIndex ls(units);
    Context lc{35,52,ls,rules,field};wolf.u.fighter.x_centi=1700;
    auto ret=mob_policy(wolf.ai,wolf.u,lc);assert(ret.move==MoveMode::return_home&&ret.goal==wolf.u.home);
    // Two would-be assistants from one den: stable lowest eligible ID only.
    Body leader({Kind::creature,510,1},{1000,1200},4,255,0);
    Body helper1({Kind::creature,511,1},{1000,1600},4,255,0);
    Body helper2({Kind::creature,512,1},{1000,800},4,255,0);
    npc.u.fighter.x_centi=1400;leader.u.phase=Phase::fight;leader.u.desired_target=npcref;
    units={leader.u,helper1.u,helper2.u,npc.u};SenseIndex ps(units);Context pc{50,52,ps,rules,field};
    mob_policy(helper1.ai,helper1.u,pc);mob_policy(helper2.ai,helper2.u,pc);
    pc.tick=55;mob_policy(helper1.ai,helper1.u,pc);mob_policy(helper2.ai,helper2.u,pc);
    assert(helper1.ai.assist_leader==leader.u.fighter.ref&&!helper2.ai.assist_leader);
    // An actual area cast from sentinel triggers available avoidance and only
    // produces a movement command. The policy does not alter either HP.
    Body sentinel({Kind::creature,600,1},{1000,1200},65,255,6);
    uint32_t cautious=2;while(personality(52,cautious).caution<30||mmo::characters::play_skills(cautious).reaction<70)cautious++;
    Body ranger({Kind::npc,cautious,1},{1255,1200},65,1);
    sentinel.u.state.cast={sentinel.u.fighter.ref,1097,1,112,100,false,true};
    ranger.ai.owner=ranger.u.fighter.ref;ranger.ai.target=sentinel.u.fighter.ref;
    units={sentinel.u,ranger.u};SenseIndex ds(units);Context dc{100,52,ds,rules,field};
    auto dodge=npc_policy(ranger.ai,ranger.u,dc);
    assert(dodge.move==MoveMode::evade&&distance(dodge.goal,position(sentinel.u.fighter))>280);
    assert(sentinel.hp==sentinel.u.fighter.max_hp&&ranger.hp==ranger.u.fighter.max_hp);
    std::cout<<"POLICY PASS: neutral/aggro, idempotent actual hit threat, LOS, designated pack assist, leash and real cast avoidance\n";
}
struct Result {
    int outcome=0,hp=0,mob_hp=0,hits=0,casts=0,evades=0,ticks=0;
    uint64_t digest=0;
    auto tuple()const{return std::tie(outcome,hp,mob_hp,hits,casts,evades,ticks,digest);}
};
Result fight(unsigned seed){
    constexpr int lo[]={1,2,10,40,25,25,60,80},hi[]={8,10,25,60,38,40,80,100};
    const int kind=seed%8,job=(seed/8)%3,L=lo[kind]+int(seed/24)% (hi[kind]-lo[kind]+1);
    Field field;GameRules rules(field);Battle battle;
    Body mob({Kind::creature,9000+seed,1},{1250,1200},L,255,kind);
    Body npc({Kind::npc,2+(seed%100),1},{1600+int(seed%4)*40,1200},L,job);
    npc.ai.owner=npc.u.fighter.ref;npc.ai.target=mob.u.fighter.ref;
    Result result;std::set<Ref> deaths;uint64_t last_event=0;
    for(uint64_t t=1;t<=450;t++){
        snapshot(mob,battle);snapshot(npc,battle);
        const std::vector<Unit> units{npc.u,mob.u};SenseIndex index(units);
        Context c{t,52+seed,index,rules,field};
        Decision n=npc_policy(npc.ai,npc.u,c),m=mob_policy(mob.ai,mob.u,c);
        result.evades+=n.move==MoveMode::evade;
        // Test harness sends real Requests and moves in bounded world units;
        // it does not edit HP/loot or award an artificial victory.
        for(auto&r:n.requests)assert(battle.submit(r)==SubmitCode::queued);
        for(auto&r:m.requests)assert(battle.submit(r)==SubmitCode::queued);
        move(npc,n,field);move(mob,m,field);
        std::vector<FighterView> views{npc.u.fighter,mob.u.fighter};
        assert(battle.step(t,views,rules));
        for(auto&e:battle.events()){
            assert(e.id>last_event);last_event=e.id;
            result.digest=result.digest*0x9e3779b97f4a7c15ull+e.id+uint64_t(e.kind)*13+e.source.id*7+e.target.id*19+uint64_t(e.amount);
            if(e.kind==EventKind::hit&&e.amount>0)result.hits++;
            if(e.kind==EventKind::cast_start)result.casts++;
            if(e.kind==EventKind::death)assert(deaths.insert(e.target).second);
        }
        observe_events(npc.ai,npc.u.fighter.ref,battle.events(),t);
        observe_events(mob.ai,mob.u.fighter.ref,battle.events(),t);
        assert(npc.hp>=0&&mob.hp>=0);
        result.ticks=int(t);
        if(npc.hp==0||mob.hp==0){result.outcome=npc.hp==0?(mob.hp==0?4:2):1;break;}
        if(n.move==MoveMode::recover&&distance(position(npc.u.fighter),mob.u.den_center)>1500){
            result.outcome=3;break; // physically escaped, not death or fake XP
        }
        if(m.reached_home&&mob.ai.phase==Phase::recover){result.outcome=5;break;}
    }
    result.hp=npc.hp;result.mob_hp=mob.hp;return result;
}
using mmo::characters::PlaySkills;
void skill_checks(){
    Field field;GameRules rules(field);
    Body npc({Kind::npc,2,1},{1200,1200},30,1);
    Body mob({Kind::creature,300,1},{1500,1200},30,255,0);
    Body ally({Kind::npc,5,1},{1350,1200},30,1);
    const auto foe=mob.u.fighter.ref;
    Brain base;base.owner=npc.u.fighter.ref;base.target=foe;
    auto run=[&](Brain& b,PlaySkills s,uint64_t tick=100){
        std::vector<Unit> units{npc.u,mob.u,ally.u};SenseIndex senses(units);
        return detail::decide_npc(b,npc.u,{tick,52,senses,rules,field},s);
    };
    auto cast=[](const Decision&d){
        for(auto&r:d.requests)if(r.kind==CommandKind::Cast)return r;
        return Request{};
    };
    const PlaySkills high{100,100,100,100,100,100,100};
    auto s=high;
    // Keep body, terrain, enemy, existing traits and equipment constant.
    Brain a=base,b=base;
    mob.u.state.cast={npc.u.fighter.ref,1001,1,106,100,false,true};
    s.reaction=0;
    assert(cast(run(a,high)).ability==204&&cast(run(b,s)).ability!=204);
    npc.u.state.cast={foe,204,1,103,100,false,true};
    auto ongoing=run(a,high,101);
    assert(ongoing.move==MoveMode::hold&&ongoing.requests.empty());
    npc.u.state.cast={};s=high;s.tactics=0;a=b=base;
    assert(cast(run(a,high)).ability==204&&cast(run(b,s)).ability!=204);
    mob.u.state.cast={};a=b=base;s=high;s.rotation=40;
    assert(cast(run(a,high)).ability==203&&cast(run(b,s)).ability==201);
    s=high;s.resources=0;a=b=base;
    npc.res=recover_energy_percent(personality(52,2))+10;
    assert(!cast(run(a,high)).ability&&cast(run(b,s)).ability==203);
    npc.res=100;npc.u.skills.clear();mob.u.fighter.x_centi=1350;
    s=high;s.positioning=0;a=b=base;
    assert(run(a,high).move==MoveMode::seek&&run(b,s).move==MoveMode::hold);
    npc.u.fighter.job=2;npc.u.skills={301,302,303,304};
    mob.u.desired_target=ally.u.fighter.ref;ally.hp=ally.u.fighter.max_hp/3;
    a=b=base;s=high;s.teamwork=0;
    auto rescue=cast(run(a,high));
    assert(rescue.target==ally.u.fighter.ref&&rescue.ability==303&&cast(run(b,s)).target==foe);
    npc.u.fighter.job=1;npc.u.skills={201,202,203,204};
    mob.u.fighter.x_centi=1500;a=b=base;
    assert(cast(run(a,high)).ability==202&&cast(run(b,s)).ability==203);
    mob.u.desired_target={};a=base;
    assert(cast(run(a,high)).target==foe);
    // A scheduled break blocks a fresh pull, never self-defense. The
    // resident can still acquire the very same prey during a grind window.
    const auto plan=mmo::characters::leveling_routine(npc.u.fighter.ref.id);
    bool hunted=false,defended=false;
    for(int tick=1;tick<=plan.period_ticks;tick++){
        Brain idle=base;idle.target={};
        auto decision=run(idle,high,tick);
        if(plan.on_break(tick)){
            assert(!decision.desired_target);
            if(!defended){
                idle.threat.push_back({foe,10,uint64_t(tick)});
                assert(run(idle,high,tick).desired_target==foe);
                defended=true;
            }
        }else if(decision.desired_target==foe)hunted=true;
    }
    assert(hunted&&defended);
    s=high;s.persistence=0;a=b=base;a.phase=b.phase=Phase::fight;mob.hp=0;
    run(a,high);run(b,s);
    assert(a.next_plan==105&&b.next_plan==205);
    assert(npc.hp==npc.u.fighter.max_hp&&npc.res==100);
    std::cout<<"All seven decision axes isolated, no direct HP/resource writes.\n";
}
// Mirror two policies with identical bodies, including class and level.
// No free hits, stat bonuses or special permissions for the stronger profile.
int duel(int job,int level,int gap,bool swap,PlaySkills specialist,PlaySkills novice){
    Field field;GameRules rules(field);Battle battle;
    Body left({Kind::npc,2,1},{900,1200},level,job),right({Kind::npc,3,1},{900+gap,1200},level,job);
    left.u.fighter.space=right.u.fighter.space=1;
    auto& expert=swap?right:left;auto& other=swap?left:right;
    for(uint64_t tick=1;tick<=900;tick++){
        snapshot(left,battle);snapshot(right,battle);
        std::vector<Unit> units{left.u,right.u};SenseIndex senses(units);
        Context c{tick,52,senses,rules,field};
        auto x=detail::decide_npc(expert.ai,expert.u,c,specialist);
        auto y=detail::decide_npc(other.ai,other.u,c,novice);
        for(auto&r:x.requests)assert(battle.submit(r)==SubmitCode::queued);
        for(auto&r:y.requests)assert(battle.submit(r)==SubmitCode::queued);
        move(expert,x,field);move(other,y,field);
        std::vector<FighterView> views{left.u.fighter,right.u.fighter};
        assert(battle.step(tick,views,rules));
        for(auto* u:{&left,&right})observe_events(u->ai,u->u.fighter.ref,battle.events(),tick);
        if(!expert.hp||!other.hp)return (expert.hp>0)-(other.hp>0);
    }
    return 0;
}
void paired_duels(){
    int wins=0,losses=0,draws=0;
    for(int job=0;job<3;job++)for(int level:{1,10,40,85})for(int gap:{110,260,440,650,950})for(bool swap:{false,true}){
        int result=duel(job,level,gap,swap,mmo::characters::play_skills(2),{20,20,20,20,20,20,95});
        wins+=result>0;losses+=result<0;draws+=!result;
    }
    std::cout<<"Mirror duels, skilled/impatient vs novice/persistent: "<<wins<<" wins, "<<losses<<" losses, "<<draws<<" draws\n";
    assert(wins>=90&&wins+losses>=110);
}
int main(){
    policy_checks();skill_checks();paired_duels();
    int outcomes[6]{},hits=0,casts=0,evades=0;
    for(unsigned seed=0;seed<1000;seed++){
        auto a=fight(seed),b=fight(seed);assert(a.tuple()==b.tuple());
        if(a.outcome==0)std::cerr<<"TIMEOUT "<<seed<<" kind="<<seed%8<<" job="<<(seed/8)%3<<" hp="<<a.hp<<" mob="<<a.mob_hp<<" hits="<<a.hits<<" casts="<<a.casts<<"\n";
        outcomes[a.outcome]++;hits+=a.hits;casts+=a.casts;evades+=a.evades;
    }
    assert(outcomes[1]>0&&outcomes[3]>0&&hits>1000&&casts>1000&&evades>0);
    std::cout<<"BATTLE AI 1000x2 repeat: identical outcomes/digests; win="<<outcomes[1]
        <<" loss="<<outcomes[2]<<" physically escaped="<<outcomes[3]<<" double_KO="<<outcomes[4]
        <<" mob_return="<<outcomes[5]<<" timeout="<<outcomes[0]<<"; hits="<<hits<<" casts="<<casts<<" dodge_ticks="<<evades<<"\n";
}
