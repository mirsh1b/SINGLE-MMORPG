#include "../../native/core/world.hpp"
#include "../../native/combat/classes.hpp"
#include <cassert>
#include <algorithm>
#include <iostream>
#include <set>
#include <memory>
#include <chrono>
using namespace mmo;
using namespace mmo::combat;
namespace {
const FighterRead* get(const std::vector<FighterRead>&v,Ref r){for(auto&a:v)if(a.ref==r)return &a;return nullptr;}
struct Base {std::unique_ptr<World> world;Ref target;};
Base prepare(Job job,uint32_t seed){
    auto w=std::make_unique<World>(0,seed);w->select(job);assert(w->use_profile(0,job));
    Ref foe{};Vec goal{};double best=1e9;
    for(auto&u:w->fight_units())if(u.ref.kind==Kind::creature&&u.alive&&u.level<=4){
        auto path=w->terrain().path(w->player().pos,u.pos);
        if(!path.empty()&&distance(w->player().pos,u.pos)<best){best=distance(w->player().pos,u.pos);foe=u.ref;goal=u.pos;}
    }
    assert(foe&&w->go_to(goal));
    bool reached=false;
    for(int k=0;k<5000;k++){
        w->tick();
        auto v=w->fight_units();auto*u=get(v,foe);
        if(u&&u->alive&&distance(w->player().pos,u->pos)<7&&w->combat_los(0,w->player().pos,u->pos)){reached=true;break;}
        assert(w->player().hp>0);
    }
    assert(reached);
    return {std::move(w),foe};
}
struct Outcome {int wins=0,losses=0,hits=0,loot_claims=0;uint64_t ticks=0;};
void command(World&w,Ref foe,uint32_t seed,int step){
    auto snap=w.fight_view(w.player_ref());
    if(step==0){auto v=w.fight_units();auto*t=get(v,foe);assert(t&&t->alive&&w.select_at(t->pos)&&w.toggle_auto());}
    if(w.player().hp<=0||snap.cast.active||step%int(3+seed%9)!=0)return;
    const auto job=w.player().job;
    SkillId id=job==Job::warrior?101:job==Job::ranger?201:301;
    if((seed%4==0||w.player().hp*2<stats(w.player()).hp)&&job!=Job::ranger)
        id=job==Job::warrior?102:302;
    if(seed%5==0&&job==Job::ranger)id=202;
    w.cast_skill(id);
}
void visible_queries(const World&w,volatile uint64_t& checksum){
    // Native read-only queries corresponding to visible map/target display.
    // The actual Godot atlas toggle is a separate manual/UI gate.
    checksum+=w.terrain().bytes().size()+w.terrain().interiors().size();
    auto units=w.fight_units();
    for(auto&v:units){checksum+=v.ref.id+uint64_t(v.hp);if(v.ref.kind==Kind::player)checksum+=w.fight_view(v.ref).cooldowns.size();}
}
Outcome pair(Base&base,uint32_t scenario){
    World a=*base.world,b=*base.world;
    const auto hero=a.player_ref();const auto foe=base.target;
    std::set<Ref> dead;
    Outcome out;volatile uint64_t checksum=0;
    for(int step=0;step<1400;step++){
        command(a,foe,scenario,step);command(b,foe,scenario,step);
        int prev_level=a.player().level,prev_xp=a.player().xp;
        visible_queries(b,checksum);
        a.tick();b.tick();
        auto av=a.fight_units(),bv=b.fight_units();
        assert(av.size()==bv.size()&&a.fight_events().size()==b.fight_events().size());
        for(size_t i=0;i<av.size();i++){
            auto&x=av[i];auto&y=bv[i];
            assert(x.ref==y.ref&&x.hp==y.hp&&x.resource==y.resource&&x.pos.x==y.pos.x&&x.pos.y==y.pos.y);
            assert(x.hp>=0&&x.hp<=x.max_hp&&x.resource>=0&&x.resource<=x.max_resource);
        }
        for(size_t i=0;i<a.fight_events().size();i++){
            auto&e=a.fight_events()[i],&f=b.fight_events()[i];
            assert(e.id==f.id&&e.kind==f.kind&&e.source==f.source&&e.target==f.target&&e.amount==f.amount&&e.ability==f.ability);
            if(e.kind==EventKind::hit&&e.amount>0)++out.hits;
            if(e.kind==EventKind::death){
                assert(dead.insert(e.target).second);
                if(e.target==hero)out.losses=1;
                if(e.source==hero&&e.target.kind==Kind::creature){
                    auto*t=get(av,e.target);assert(t);
                    auto progress=add_experience(prev_level,prev_xp,xp_for_defeat(prev_level,t->level));
                    assert(progress.valid);prev_level=progress.level;prev_xp=progress.xp;
                    if(e.target==foe)out.wins=1;
                }
            }
        }
        assert(a.player().level==prev_level&&a.player().xp==prev_xp);
        assert(a.player().level==b.player().level&&a.player().xp==b.player().xp);
        ++out.ticks;
        if(out.wins||out.losses)break;
    }
    assert(out.hits>0&&(out.wins||out.losses));
    // If the actual loot roll yielded a drop within reach, claim twice in
    // both branches. Unique receipt, no second item.
    items::DeathKey near{};bool found=false;
    for(auto&[key,drop]:a.loot().drops()){
        Vec p{drop.death.x_centi/100.,drop.death.y_centi/100.};
        if(!drop.claimed&&drop.death.killer==a.owner(a.player())&&distance(p,a.player().pos)<=1.5&&a.player().hp>0){near=key;found=true;break;}
    }
    if(found){
        auto one=a.claim_loot(near),two=b.claim_loot(near);
        assert(one.code==two.code&&one.item==two.item);
        if(one){auto again=a.claim_loot(near),again_b=b.claim_loot(near);
            assert(again.replay&&again_b.replay&&again.item==one.item&&again_b.item==one.item);out.loot_claims=1;}
    }
    assert(a.encounter_checkpoint()==b.encounter_checkpoint()&&a.shared_checkpoint()==b.shared_checkpoint()&&
           items::encode(a.gear())==items::encode(b.gear())&&a.service_checkpoint()==b.service_checkpoint());
    return out;
}
}
int main(int argc,char**argv){
    int cases=argc>1?std::stoi(argv[1]):500;
    assert(cases>0&&cases<=1000);
    std::vector<Base> bases;
    for(uint32_t seed:{52u,54u})for(int job=0;job<3;job++)bases.push_back(prepare(Job(job),seed));
    Outcome total;
    auto start=std::chrono::steady_clock::now();
    for(int seed=1;seed<=cases;seed++){
        auto o=pair(bases[size_t(seed)%bases.size()],uint32_t(seed));
        total.wins+=o.wins;total.losses+=o.losses;total.hits+=o.hits;total.loot_claims+=o.loot_claims;total.ticks+=o.ticks;
        if(seed%50==0)std::cout<<"World PvE "<<seed<<"/"<<cases<<" repeated exact, cumulative hits "<<total.hits<<std::endl;
    }
    auto elapsed=std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count();
    std::cout<<"World PvE gate: "<<cases<<" paired exact runs, "<<total.wins<<" wins/"<<total.losses<<" losses, "<<total.hits
      <<" hits, "<<total.loot_claims<<" physical idempotent claims, "<<total.ticks<<" primary ticks, "<<elapsed<<"s. Native visibility queries on/off exact, actual UI gate separate.\n";
}
