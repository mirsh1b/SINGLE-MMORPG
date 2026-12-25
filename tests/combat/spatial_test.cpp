#include "../../native/combat/spatial.hpp"
#include "../../native/arena/geometry.hpp"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <iostream>
#include <limits>
#include <random>

using namespace mmo;
using namespace mmo::combat;
using namespace mmo::combat::spatial;

namespace {
struct Unit {
    int hp=100,mp=100;
    FighterView view;
    Unit(Kind kind,uint32_t id,Point pos,uint32_t space=0,uint32_t party=0){
        view.ref={kind,id,1};view.hp=&hp;view.resource=&mp;
        view.space=space;view.party=party;move(pos);
    }
    void move(Point p){view.x_centi=p.x;view.y_centi=p.y;}
};
struct TestRules final:Rules {
    bool blocked=false,use_arena=false;
    uint32_t denied=0;
    const AbilityDef* ability(SkillId)const override{return nullptr;}
    bool permission(const FighterView& a,const FighterView& b,bool help)const override{
        return a.space==b.space&&b.ref.id!=denied&&(help||a.ref!=b.ref);
    }
    bool los(const FighterView& a,const FighterView& b)const override{
        if(blocked||a.space!=b.space)return false;
        if(!use_arena)return true;
        return arena::los({a.x_centi/100.,a.y_centi/100.},{b.x_centi/100.,b.y_centi/100.});
    }
};
Pattern circle(int range=500,int radius=200,int n=3){
    return {Shape::circle,TargetMode::enemy_area,range,radius,0,uint8_t(n)};
}
Pattern cone(int range=500,int slope=10000){
    return {Shape::cone,TargetMode::enemy_area,range,0,slope,64};
}
Pattern corridor(int range=500,int width=100){
    return {Shape::corridor,TargetMode::enemy_area,range,width,0,64};
}
Point ap(int x,int y){return {arena::origin_x*100+x,arena::origin_y*100+y};}
void test_lock_and_geometry(){
    TestRules rules;
    Unit caster(Kind::player,1,{0,0}),aim(Kind::creature,2,{300,0});
    auto l=lock(circle(),caster.view,aim.view,10,20,rules);
    assert(l&&valid(l.telegraph));
    const auto record=freeze(l.telegraph);
    assert(record&&!record.empty()&&FixedAim{}.empty());
    const auto expanded=expand(record,TargetMode::enemy_area,caster.view.ref,20);
    assert(valid(expanded)&&expanded.origin==l.telegraph.origin&&expanded.aim==l.telegraph.aim);
    assert(expanded.start_tick==10&&expanded.impact_tick==20);
    auto damaged=record;damaged.shape=Shape::none;
    assert(!damaged&&!damaged.empty()&&!valid(expand(damaged,TargetMode::enemy_area,caster.view.ref,20)));
    assert(contains(l.telegraph,{500,0})&&!contains(l.telegraph,{501,0}));
    assert(contains(l.telegraph,{300,-200})&&!contains(l.telegraph,{300,-201}));
    assert(footprint(l.telegraph).center==at(aim.view)&&footprint(l.telegraph).range_centi==200);
    aim.move({400,400}); // aim remains locked at original location
    assert(l.telegraph.aim==(Point{300,0})&&!contains(l.telegraph,at(aim.view)));
    aim.move({300,0});
    l=lock(cone(),caster.view,aim.view,10,20,rules);
    assert(l&&contains(l.telegraph,{0,0})&&contains(l.telegraph,{500,0}));
    assert(!contains(l.telegraph,{501,0})&&!contains(l.telegraph,{-1,0}));
    assert(contains(l.telegraph,{200,200})&&!contains(l.telegraph,{200,201}));
    assert(contains(l.telegraph,{300,-300})&&!contains(l.telegraph,{300,-301}));
    assert(!contains(l.telegraph,{400,400})); // angle is not sufficient: real reach
    l=lock(corridor(),caster.view,aim.view,10,20,rules);
    assert(l&&contains(l.telegraph,{500,100})&&contains(l.telegraph,{0,-100}));
    assert(!contains(l.telegraph,{500,101})&&!contains(l.telegraph,{501,0}));
    assert(!contains(l.telegraph,{-1,0})&&footprint(l.telegraph).range_centi==600);
    aim.move({100,100});
    l=lock(corridor(),caster.view,aim.view,10,20,rules);
    assert(l&&contains(l.telegraph,{350,350})&&!contains(l.telegraph,{360,360}));
    assert(contains(l.telegraph,{100,0})&&!contains(l.telegraph,{142,0}));
    l=lock(cone(),caster.view,aim.view,10,20,rules);
    assert(l&&contains(l.telegraph,{100,0})&&contains(l.telegraph,{0,100}));
    assert(!contains(l.telegraph,{100,-1})&&!contains(l.telegraph,{-1,100}));

    assert(!lock(circle(-1),caster.view,aim.view,10,20,rules));
    assert(!lock(circle(max_extent_centi+1),caster.view,aim.view,10,20,rules));
    assert(!lock(circle(500,0),caster.view,aim.view,10,20,rules));
    assert(!lock(circle(500,200,0),caster.view,aim.view,10,20,rules));
    auto bad=cone();bad.audience=TargetMode::enemy;assert(!valid(bad));
    bad=cone();bad.shape=static_cast<Shape>(255);assert(!valid(bad));
    assert(!lock(circle(),caster.view,aim.view,0,20,rules));
    assert(!lock(circle(),caster.view,aim.view,20,19,rules));
    assert(!lock(circle(),caster.view,aim.view,20,65556,rules));
    assert(!lock(circle(),caster.view,aim.view,20,std::numeric_limits<uint64_t>::max(),rules));
    aim.move({501,0});
    assert(lock(circle(),caster.view,aim.view,10,20,rules).reason==RejectReason::out_of_range);
    aim.move({100,0});rules.blocked=true;
    assert(lock(cone(),caster.view,aim.view,10,20,rules).reason==RejectReason::no_los);
    rules.blocked=false;rules.denied=aim.view.ref.id;
    assert(lock(cone(),caster.view,aim.view,10,20,rules).reason==RejectReason::forbidden);
    rules.denied=0;aim.view.space=1;
    assert(lock(cone(),caster.view,aim.view,10,20,rules).reason==RejectReason::wrong_space);
    aim.view.space=0;aim.hp=0;
    assert(lock(cone(),caster.view,aim.view,10,20,rules).reason==RejectReason::dead);
    aim.hp=100;aim.move({0,0});
    assert(lock(cone(),caster.view,aim.view,10,20,rules).reason==RejectReason::invalid_command);
    assert(lock(circle(),caster.view,caster.view,10,20,rules).reason==RejectReason::forbidden);
    assert(lock(circle(0),caster.view,caster.view,10,20,rules));
    assert(!contains(Telegraph{}, {0,0}));
}
void test_dodge_and_contract(){
    TestRules rules;
    Unit caster(Kind::player,1,{0,0}),aim(Kind::creature,2,{300,0});
    Unit n1(Kind::creature,3,{400,0}),n2(Kind::creature,4,{200,0});
    Unit enters(Kind::creature,5,{700,0}),denied(Kind::npc,6,{300,0});
    Unit other_space(Kind::creature,7,{300,0},1),dead(Kind::creature,8,{300,0});
    dead.hp=0;rules.denied=6;
    auto l=lock(circle(500,200,2),caster.view,aim.view,10,20,rules);
    assert(l);aim.move({600,0});enters.move({300,10});
    std::vector<FighterView*> candidates{&other_space.view,&n2.view,&denied.view,&aim.view,
        &caster.view,&enters.view,&dead.view,&n1.view,&n1.view,nullptr};
    auto r=resolve(l.telegraph,caster.view,candidates,20,rules);
    const std::vector<Ref> want{enters.view.ref,n1.view.ref};
    assert(r&&r.targets==want); // escaped aim misses; real late arrival hits; tie by Ref
    std::reverse(candidates.begin(),candidates.end());
    assert(resolve(l.telegraph,caster.view,candidates,20,rules).targets==want);
    assert(!resolve(l.telegraph,caster.view,candidates,19,rules));
    assert(!resolve(l.telegraph,caster.view,candidates,21,rules));
    ++caster.view.ref.life;
    assert(resolve(l.telegraph,caster.view,candidates,20,rules).reason==RejectReason::invalid_target);
    --caster.view.ref.life;caster.view.space=2;
    assert(resolve(l.telegraph,caster.view,candidates,20,rules).reason==RejectReason::wrong_space);
    caster.view.space=0;caster.hp=0;
    assert(resolve(l.telegraph,caster.view,candidates,20,rules).reason==RejectReason::dead);
    caster.hp=100;caster.move({-300,0});
    assert(resolve(l.telegraph,caster.view,candidates,20,rules).reason==RejectReason::out_of_range);
    caster.move({0,0});rules.blocked=true;
    assert(resolve(l.telegraph,caster.view,candidates,20,rules).reason==RejectReason::no_los);
    rules.blocked=false;rules.denied=0;
    r=resolve(l.telegraph,caster.view,{},20,rules);
    assert(r&&r.targets.empty()); // an empty area is an accepted whiff

    aim.move({300,0});l=lock(cone(),caster.view,aim.view,10,20,rules);
    assert(l);caster.move({1,0}); // the directed origin is locked too
    assert(resolve(l.telegraph,caster.view,candidates,20,rules).reason==RejectReason::moving);
    caster.move({0,0});aim.move({100,200}); // outside original cone
    r=resolve(l.telegraph,caster.view,{&aim.view},20,rules);assert(r&&r.targets.empty());

    caster.view.party=12;n1.view.party=12;n2.view.party=13;
    Pattern party=circle(0,500,5);party.audience=TargetMode::party_area;
    l=lock(party,caster.view,caster.view,10,20,rules);assert(l);
    r=resolve(l.telegraph,caster.view,{&n2.view,&n1.view,&caster.view},20,rules);
    assert(r&&r.targets==(std::vector<Ref>{caster.view.ref,n1.view.ref}));
    caster.view.party=0;r=resolve(l.telegraph,caster.view,{&n1.view,&caster.view},20,rules);
    assert(r&&r.targets==(std::vector<Ref>{caster.view.ref}));
}
void test_real_cover(){
    TestRules rules;rules.use_arena=true;
    Unit caster(Kind::player,1,ap(550,550),91),aim(Kind::npc,2,ap(750,550),91);
    Unit behind(Kind::npc,3,ap(1050,550),91),open(Kind::npc,4,ap(750,750),91);
    assert(rules.los(caster.view,aim.view)&&!rules.los(caster.view,behind.view));
    auto l=lock(cone(700),caster.view,aim.view,10,20,rules);assert(l);
    assert(contains(l.telegraph,at(behind.view)));
    auto r=resolve(l.telegraph,caster.view,{&behind.view,&aim.view,&open.view},20,rules);
    assert(r&&r.targets==(std::vector<Ref>{aim.view.ref,open.view.ref}));

    // The caster can see both, but the center of the area and the victim
    // are separated by a real existing arena pillar. Do not bend around it.
    caster.move(ap(1050,750));aim.move(ap(750,750));behind.move(ap(1050,550));
    assert(rules.los(caster.view,aim.view)&&rules.los(caster.view,behind.view));
    assert(!rules.los(aim.view,behind.view));
    l=lock(circle(400,400),caster.view,aim.view,10,20,rules);assert(l);
    assert(contains(l.telegraph,at(behind.view)));
    r=resolve(l.telegraph,caster.view,{&behind.view,&aim.view},20,rules);
    assert(r&&r.targets==(std::vector<Ref>{aim.view.ref}));
}
void test_random_exactness(){
    std::mt19937 rng(121225);
    TestRules rules;
    Unit caster(Kind::npc,1,{900000,-900000}),aim(Kind::creature,2,{900001,-900000});
    auto rnd=[&](int n){return int(rng()%uint32_t(2*n+1))-n;};
    for(int i=0;i<20000;++i){
        auto p=i%2?corridor(10000,3000):cone(10000,10000);
        const int ax=rnd(6000),ay=rnd(6000);
        if(!ax&&!ay)continue;
        aim.move({900000+ax,-900000+ay});
        auto l=lock(p,caster.view,aim.view,8,9,rules);assert(l);
        const int x=rnd(16000),y=rnd(16000);
        Point point{900000+x,-900000+y};
        const long double len=std::sqrt(static_cast<long double>(ax)*ax+static_cast<long double>(ay)*ay);
        const long double along=(static_cast<long double>(ax)*x+static_cast<long double>(ay)*y)/len;
        const long double across=std::abs(static_cast<long double>(ax)*y-static_cast<long double>(ay)*x)/len;
        const bool got=contains(l.telegraph,point);
        // Oracle is independent projected distances; skip tiny tolerance around
        // thresholds since production geometry uses exact integer inequalities.
        if(i%2&&std::abs(along-10000)>1e-8&&std::abs(across-3000)>1e-8)
            assert(got==(along>=0&&along<=10000&&across<=3000));
        if(!(i%2)){
            const auto radius=std::hypot(static_cast<long double>(x),static_cast<long double>(y));
            if(std::abs(across-along)>1e-8&&std::abs(radius-10000)>1e-8)
                assert(got==(along>=0&&across<=along&&radius<=10000));
        }
        if(got){
            const auto fp=footprint(l.telegraph);
            assert(std::hypot(double(point.x-fp.center.x),double(point.y-fp.center.y))<=fp.range_centi);
        }
        // Rotate both vectors by 90 degrees: same exact boundary behavior.
        aim.move({900000-ay,-900000+ax});
        auto rotated=lock(p,caster.view,aim.view,8,9,rules);assert(rotated);
        assert(got==contains(rotated.telegraph,{900000-y,-900000+x}));
    }
    aim.move({910000,-900000});
    auto l=lock(corridor(10000,10000),caster.view,aim.view,8,9,rules);assert(l);
    assert(contains(l.telegraph,{910000,-890000}));
    assert(!contains(l.telegraph,{std::numeric_limits<int32_t>::max(),0}));
    l.telegraph.aim.x=std::numeric_limits<int32_t>::min();assert(!valid(l.telegraph));
}
void test_population_order(){
    TestRules rules;
    Unit caster(Kind::npc,1,{0,0}),aim(Kind::creature,2,{300,0});
    auto l=lock(circle(500,200,64),caster.view,aim.view,1,10,rules);assert(l);
    // 1999 separate stable native identities, deliberately presented out of order.
    std::vector<Unit> units;units.reserve(1999);
    std::vector<FighterView*> candidates;
    for(uint32_t i=0;i<1999;++i){
        units.emplace_back(Kind::creature,i+10,Point{int(i%101)+250,int(i/101)-10},i%7==0?1:0);
        candidates.push_back(&units.back().view);
    }
    const auto first=resolve(l.telegraph,caster.view,candidates,10,rules);
    assert(first&&first.targets.size()==64);
    std::mt19937 rng(99821);
    for(int i=0;i<100;++i){
        std::shuffle(candidates.begin(),candidates.end(),rng);
        assert(resolve(l.telegraph,caster.view,candidates,10,rules).targets==first.targets);
    }
    assert(caster.hp==100&&caster.mp==100); // geometry does not mutate HP/MP
}
}
int main(){
    test_lock_and_geometry();test_dodge_and_contract();test_real_cover();
    test_random_exactness();test_population_order();
    std::cout<<"Spatial telegraphs: exact circle/cone/corridor, dodge, arena cover, 20k geometric crosschecks, 1999 candidates x100 order replays.\n";
}
