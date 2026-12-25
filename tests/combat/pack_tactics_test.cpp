#include "../../native/combat/ai_pack.hpp"
#include "../../native/combat/ai_checkpoint.hpp"
#include "../../native/combat/battle.hpp"
#include "../../native/core/world.hpp"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <iostream>
#include <map>
#include <set>
#include <tuple>

using namespace mmo;
using namespace mmo::combat;
using namespace mmo::combat::ai;
struct Field final:Ground {
    bool wall=false,narrow=false,sanctuary=false;
    bool clear(uint32_t,Point p)const override{
        return p.x>=0&&p.x<=3600&&p.y>=0&&p.y<=2800&&
               !(wall&&p.x>=950&&p.x<=1050&&p.y>=1375&&p.y<=1425)&&
               (!narrow||(p.y>=1480&&p.y<=1520));
    }
    bool reachable(uint32_t s,Point a,Point b)const override{
        if(!clear(s,a)||!clear(s,b))return false;
        int n=std::max(1,int(distance(a,b)/10));
        for(int i=1;i<=n;++i)if(!clear(s,{a.x+(b.x-a.x)*i/n,a.y+(b.y-a.y)*i/n}))return false;
        return true;
    }
    bool protected_zone(uint32_t s,Point p)const override{return sanctuary&&s==0&&p.x>=1400;}
};
struct GameRules final:Rules {
    const Field& ground;explicit GameRules(const Field& f):ground(f){}
    const AbilityDef* ability(SkillId id)const override{return monster_ability(id);}
    bool permission(const FighterView&a,const FighterView&b,bool friendly)const override{
        bool allied=(a.ref.kind==Kind::creature)==(b.ref.kind==Kind::creature);
        return a.space==b.space&&(friendly?allied:!allied)&&
            !ground.protected_zone(a.space,position(a))&&!ground.protected_zone(b.space,position(b));
    }
    bool los(const FighterView&a,const FighterView&b)const override{
        return a.space==b.space&&ground.reachable(a.space,position(a),position(b));
    }
};
struct Body {
    int hp=100,res=100;Unit u{};Brain ai{};
    Body(Ref id,Point pos,int species=-1,Point center={1000,1200}){
        auto& f=u.fighter;
        f.ref=id;f.x_centi=pos.x;f.y_centi=pos.y;f.level=4;f.hp=&hp;f.resource=&res;
        f.max_hp=100;f.max_resource=100;f.base_damage=8;u.species=species;u.home=pos;u.den_center=center;u.den=1;u.roam=600;
        if(species>=0){
            auto& m=profile(species);f.max_hp=monster_hp(species,f.level);f.job=255;
            f.base_damage=monster_damage(f.level);f.armor=monster_armor(species,f.level);f.reach_centi=m.reach;
            f.attack_ticks=m.auto_period;f.auto_windup=m.auto_windup;f.auto_damage_bp=m.auto_damage_bp;
            f.max_resource=0;res=0;u.speed=m.speed;
        }else{f.job=0;f.max_hp=240;f.reach_centi=130;}
        hp=f.max_hp;ai.owner=id;ai.last_position=pos;
    }
    Body(const Body&)=delete;Body& operator=(const Body&)=delete;
    void focus(Ref ref,Ref leader={}){
        ai.target=ref;ai.phase=Phase::fight;ai.assist_leader=leader;
        u.desired_target=ref;u.phase=Phase::fight;u.assist_leader=leader;
    }
    void sync(const Battle& battle){
        u.state=battle.view(u.fighter.ref);u.phase=ai.phase;u.desired_target=ai.target;u.assist_leader=ai.assist_leader;
    }
    void move(const Decision&d,const Field&field){
        u.fighter.moving=false;
        if(d.move!=MoveMode::seek&&d.move!=MoveMode::evade&&d.move!=MoveMode::return_home)return;
        auto p=position(u.fighter);auto len=distance(p,d.goal);if(len<.5)return;
        double step=std::min(len,d.speed/10.);
        Point next{int32_t(std::lround(p.x+(d.goal.x-p.x)*step/len)),int32_t(std::lround(p.y+(d.goal.y-p.y)*step/len))};
        if(field.reachable(u.fighter.space,p,next)){
            u.fighter.x_centi=next.x;u.fighter.y_centi=next.y;u.fighter.moving=next!=p;
        }
    }
};
void recruitment(){
    Field field;GameRules rules(field);
    Body lead({Kind::creature,100,1},{1000,1200},0),
         low({Kind::creature,101,1},{1000,1600},0),high({Kind::creature,102,1},{1000,800},0),
         victim({Kind::player,1,1},{1450,1200}),other({Kind::npc,2,1},{1500,1250});
    auto hero=victim.u.fighter.ref;auto leadref=lead.u.fighter.ref;
    lead.focus(hero);
    auto evaluate=[&](Body&b,uint64_t tick){
        const std::vector<Unit> snap{high.u,victim.u,lead.u,other.u,low.u};
        SenseIndex senses(snap);Context ctx{tick,52,senses,rules,field};
        return mob_policy(b.ai,b.u,ctx);
    };
    field.wall=true; // lower ID is unable to hear/see the actual leader across the wall
    evaluate(low,10);evaluate(high,10);
    assert(!low.ai.target&&high.ai.target==hero&&high.ai.assist_leader==leadref);
    high.focus(hero,leadref);high.u.fighter.y_centi=1850;field.wall=false;
    // Already serving leader outside immediate call radius; no duplicate.
    evaluate(low,15);assert(!low.ai.target&&!low.ai.assist_leader);
    // The leader's real target changed; independent damage overrides coordination.
    lead.focus(other.u.fighter.ref);
    evaluate(high,16);assert(high.ai.target==other.u.fighter.ref&&high.ai.assist_leader==leadref);
    high.focus(hero,leadref);
    Event hit;hit.id=1;hit.tick=17;hit.kind=EventKind::hit;hit.source=hero;hit.target=high.u.fighter.ref;hit.amount=5;
    observe_events(high.ai,high.u.fighter.ref,{hit},17);
    evaluate(high,17);assert(high.ai.target==hero&&!high.ai.assist_leader);
    // Losing the lead causes a purely assisting unit to return rather than
    // receiving new aggro through an extinct generation.
    high.ai.threat.clear();high.focus(hero,leadref);lead.hp=0;
    auto d=evaluate(high,18);assert(d.move==MoveMode::return_home&&!high.ai.target&&!high.ai.assist_leader);
    lead.hp=lead.u.fighter.max_hp;lead.u.fighter.ref.life=2;high.focus(hero,leadref);
    d=evaluate(high,19);assert(d.move==MoveMode::return_home&&!high.ai.assist_leader);
    // Sanctuary and other encounter spaces never provide a recruitment signal.
    low.ai=Brain{};low.ai.owner=low.u.fighter.ref;field.sanctuary=true;lead.focus(hero);high.u.phase=Phase::patrol;
    evaluate(low,20);assert(!low.ai.target);
    field.sanctuary=false;lead.u.fighter.space=2;evaluate(low,25);assert(!low.ai.target);
}
void formation_checks(){
    Field field;GameRules rules(field);
    Body victim({Kind::player,1,1},{1800,1500}),lead({Kind::creature,10,1},{1700,1500},0,{1800,1500}),
         wing({Kind::creature,11,1},{1690,1500},0,{1800,1500}),third({Kind::creature,12,1},{1660,1500},0,{1800,1500});
    for(auto*b:{&lead,&wing,&third})b->focus(victim.u.fighter.ref);
    auto decide=[&](Body&b,bool reverse){
        std::vector<Unit> snap{victim.u,lead.u,wing.u,third.u};
        if(reverse)std::reverse(snap.begin(),snap.end());
        SenseIndex senses(snap);Context ctx{10,52,senses,rules,field};
        return mob_policy(b.ai,b.u,ctx);
    };
    auto initial=wing.ai;
    auto a=decide(wing,false);wing.ai=initial;auto b=decide(wing,true);
    assert(a.move==MoveMode::seek&&a.goal==b.goal&&a.move==b.move&&
           detail::flank_point(victim.u,lead.u,profile(0),a.goal));
    assert(field.reachable(0,position(wing.u.fighter),a.goal));
    auto c=decide(third,true);
    assert(c.move!=MoveMode::seek||!detail::flank_point(victim.u,lead.u,profile(0),c.goal));
    // In a narrow corridor the wing can still execute a normal attack.
    field.narrow=true;wing.ai=initial;
    auto d=decide(wing,false);
    assert(d.move==MoveMode::hold&&std::any_of(d.requests.begin(),d.requests.end(),[](auto&r){return r.kind==CommandKind::Cast;}));
    field.narrow=false;
    Body raider({Kind::creature,20,1},{1500,1500},5,{1800,1500}),
         ranged({Kind::creature,21,1},{1500,1510},5,{1800,1500});
    raider.focus(victim.u.fighter.ref);ranged.focus(victim.u.fighter.ref);
    std::vector<Unit> snap{ranged.u,victim.u,raider.u};SenseIndex senses(snap);Context ctx{10,52,senses,rules,field};
    auto r=mob_policy(ranged.ai,ranged.u,ctx);
    assert(r.move==MoveMode::seek&&detail::flank_point(victim.u,raider.u,profile(5),r.goal)&&
           distance(r.goal,position(victim.u.fighter))>profile(5).reach*.48);
}
using Digest=std::tuple<int,int,int,uint64_t,int>;
Digest genuine_fight(bool reverse){
    Field field;GameRules rules(field);Battle battle;
    Body victim({Kind::player,1,1},{1800,1500}),lead({Kind::creature,10,1},{1700,1500},0,{1800,1500}),
         wing({Kind::creature,11,1},{1690,1500},0,{1800,1500});
    lead.focus(victim.u.fighter.ref);wing.focus(victim.u.fighter.ref);
    int lead_hits=0,wing_hits=0,tactics=0;uint64_t digest=0;std::set<Ref> deaths;
    for(uint64_t t=1;t<=180&&victim.hp>0;++t){
        for(auto* b:{&victim,&lead,&wing})b->sync(battle);
        std::vector<Unit> snap{victim.u,lead.u,wing.u};
        if(reverse)std::reverse(snap.begin(),snap.end());
        SenseIndex senses(snap);Context ctx{t,52,senses,rules,field};
        auto hp=victim.hp;
        Decision a,b;
        if(reverse){b=mob_policy(wing.ai,wing.u,ctx);a=mob_policy(lead.ai,lead.u,ctx);}
        else{a=mob_policy(lead.ai,lead.u,ctx);b=mob_policy(wing.ai,wing.u,ctx);}
        assert(victim.hp==hp&&lead.hp==lead.u.fighter.max_hp&&wing.hp==wing.u.fighter.max_hp);
        if(b.move==MoveMode::seek&&detail::flank_point(victim.u,lead.u,profile(0),b.goal))++tactics;
        for(auto& d:reverse?std::vector<Decision>{b,a}:std::vector<Decision>{a,b})
            for(auto& r:d.requests)assert(battle.submit(r)==SubmitCode::queued);
        lead.move(a,field);wing.move(b,field);
        std::vector<FighterView> views{victim.u.fighter,lead.u.fighter,wing.u.fighter};
        if(reverse)std::reverse(views.begin(),views.end());
        assert(battle.step(t,views,rules));
        for(auto& e:battle.events()){
            digest=digest*0x9e3779b97f4a7c15ull+e.id+uint64_t(e.kind)*13+e.source.id*7+e.target.id*19+uint64_t(e.amount);
            if(e.kind==EventKind::death)assert(deaths.insert(e.target).second);
            if(e.kind==EventKind::hit&&e.amount>0){lead_hits+=e.source==lead.u.fighter.ref;wing_hits+=e.source==wing.u.fighter.ref;}
        }
        observe_events(lead.ai,lead.u.fighter.ref,battle.events(),t);
        observe_events(wing.ai,wing.u.fighter.ref,battle.events(),t);
    }
    assert(lead_hits>0&&wing_hits>0&&tactics>0&&victim.hp>=0);
    return {lead_hits,wing_hits,tactics,digest,victim.hp};
}
std::map<Ref,Brain> brains_of(const World&w){
    auto blob=w.encounter_checkpoint();
    auto start=blob.find("\nBRAINS ");assert(start!=std::string::npos);start+=8;
    auto end=blob.find('\n',start);assert(end!=std::string::npos);
    auto size=std::stoul(blob.substr(start,end-start));assert(blob.size()>end+size);
    std::map<Ref,Brain> brains;assert(decode_brains(std::string_view(blob).substr(end+1,size),brains));return brains;
}
void live_world(){
    World w(0,52,false);assert(w.use_profile(0,Job::warrior));w.select(Job::warrior);
    const auto& dens=w.wildlife().dens();
    int den=-1;double best=1e9;Vec goal{};
    for(size_t i=0;i<dens.size();++i){
        auto& d=dens[i];Vec p{d.x+.5,d.y+.5};
        if(d.kind!=0||d.members<2||distance(p,w.player().pos)>=best||w.terrain().path(w.player().pos,p).empty())continue;
        best=distance(p,w.player().pos);goal=p;den=int(i);
    }
    assert(den>=0&&w.go_to(goal));
    const auto hero=w.player_ref();
    std::set<uint32_t> members;for(auto& c:w.wildlife().living())if(c.den==den)members.insert(c.id);
    bool stopped=false,flank=false;int hits=0;std::set<uint32_t> hit_sources;
    for(int tick=0;tick<6000&&w.player().hp>0;++tick){
        w.tick();
        if(distance(w.player().pos,goal)<7&&!stopped){
            // Real normalized input cancels the existing click route; the
            // hero holds in reachable terrain, never teleported into a den.
            w.command({{.01,0},false});stopped=true;
        }else if(stopped)w.command({});
        if(!stopped)continue;
        auto brains=brains_of(w);auto units=w.fight_units();std::map<Ref,Point> positions;
        for(auto& f:units){assert(f.hp>=0&&f.hp<=f.max_hp&&w.terrain().clear(f.pos));positions[f.ref]={int32_t(std::lround(f.pos.x*100)),int32_t(std::lround(f.pos.y*100))};}
        Ref leader{};
        for(auto&[ref,brain]:brains)if(members.count(ref.id)&&brain.target==hero&&!brain.assist_leader){leader=ref;break;}
        if(leader){
            Unit target,anchor;target.fighter.x_centi=positions[hero].x;target.fighter.y_centi=positions[hero].y;
            anchor.fighter.x_centi=positions[leader].x;anchor.fighter.y_centi=positions[leader].y;
            for(auto&[ref,brain]:brains)if(ref!=leader&&members.count(ref.id)&&brain.target==hero&&
                brain.phase==Phase::chase&&brain.had_goal&&detail::flank_point(target,anchor,profile(0),brain.planned_goal)){
                Vec p{brain.planned_goal.x/100.,brain.planned_goal.y/100.};
                assert(w.terrain().clear(p));flank=true;
            }
        }
        for(auto& e:w.fight_events())if(e.kind==EventKind::hit&&e.amount>0&&e.target==hero&&members.count(e.source.id)){++hits;hit_sources.insert(e.source.id);}
        if(flank&&hit_sources.size()>=2)break;
    }
    std::cout<<"World::tick pack den="<<den<<" tick="<<w.tick_count()<<" flank="<<flank<<" real hits="<<hits<<" attackers="<<hit_sources.size()<<" hp="<<w.player().hp<<"\n";
    assert(flank&&hit_sources.size()>=2);
    auto shared=w.shared_checkpoint(),enc=w.encounter_checkpoint(),svc=w.service_checkpoint(),gear=items::encode(w.gear());
    World clone(0,52,false);assert(clone.use_profile(0,Job::warrior));clone.player()=w.player();
    assert(clone.restore_items(gear)&&clone.restore_shared(shared)&&clone.restore_services(svc)&&clone.restore_encounter(enc));
    assert(clone.encounter_checkpoint()==enc);
    for(int i=0;i<40;++i){
        // Native reads emulate presentation without touching the policy.
        (void)clone.fight_units();(void)clone.terrain().landmarks();
        w.tick();clone.tick();
        assert(clone.encounter_checkpoint()==w.encounter_checkpoint()&&clone.shared_checkpoint()==w.shared_checkpoint());
    }
    std::cout<<"Same World ticks after checkpoint (40/40); presentation queries have no effect\n";
}
int main(){
    recruitment();formation_checks();
    auto a=genuine_fight(false),b=genuine_fight(true);assert(a==b);
    std::cout<<"Pack resolver repeat: lead hits="<<std::get<0>(a)<<" wing hits="<<std::get<1>(a)<<" flank ticks="<<std::get<2>(a)<<"\n";
    live_world();
}
