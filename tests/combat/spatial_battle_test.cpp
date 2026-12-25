#include "../../native/combat/ai_internal.hpp"
#include "../../native/combat/battle.hpp"
#include "../../native/combat/spatial.hpp"
#include <cassert>
#include <iostream>

using namespace mmo::combat;
namespace {
using spatial::Point;
struct Unit {
    int hp=100,mp=0;
    FighterView f{};
    Unit(Kind kind,uint32_t id,Point pos,uint32_t space=0){
        f.ref={kind,id,1};f.job=kind==Kind::creature?255:0;f.max_hp=100;f.max_resource=0;
        f.hp=&hp;f.resource=&mp;f.base_damage=20;f.space=space;move(pos);
    }
    void move(Point pos){f.x_centi=pos.x;f.y_centi=pos.y;}
};
struct FixtureRules final:Rules {
    uint32_t covered=0,denied=0;
    AbilityDef fixture_cone{},fixture_corridor{};
    FixtureRules(){
        fixture_cone=*ai::monster_ability(1050);
        fixture_cone.id=9001;fixture_cone.spatial_shape=spatial::Shape::cone;
        fixture_cone.range_centi=500;fixture_cone.radius_centi=0;fixture_cone.spatial_slope_bp=10000;
        fixture_corridor=fixture_cone;fixture_corridor.id=9002;
        fixture_corridor.spatial_shape=spatial::Shape::corridor;
        fixture_corridor.radius_centi=100;fixture_corridor.spatial_slope_bp=0;
    }
    const AbilityDef* ability(SkillId id)const override{
        if(id==fixture_cone.id)return &fixture_cone;
        if(id==fixture_corridor.id)return &fixture_corridor;
        return ai::monster_ability(id);
    }
    bool permission(const FighterView& a,const FighterView& b,bool help)const override{
        return !help&&a.space==b.space&&b.ref.id!=denied&&a.ref.kind!=b.ref.kind;
    }
    bool los(const FighterView& a,const FighterView& b)const override{
        return a.space==b.space&&b.ref.id!=covered;
    }
};
bool cast(Battle& b,const Unit& caster,const Unit& aim,SkillId id){
    return b.submit({caster.f.ref,aim.f.ref,1,CommandKind::Cast,id})==SubmitCode::queued;
}
int hits(const Battle& battle,Ref target={}){
    int n=0;
    for(const auto& e:battle.events())
        if(e.kind==EventKind::hit&&e.amount>0&&(!target||target==e.target))++n;
    return n;
}
struct Scenario {
    Unit troll{Kind::creature,80,{0,0}};
    Unit player{Kind::player,1,{300,0}};
    Unit arrival{Kind::npc,2,{800,0}};
    Unit cross_space{Kind::npc,3,{300,0},1};
    Unit behind{Kind::npc,4,{300,0}};
    Unit protected_one{Kind::npc,5,{300,0}};
    std::vector<FighterView> views()const{
        return {troll.f,player.f,arrival.f,cross_space.f,behind.f,protected_one.f};
    }
    void move(){player.move({600,0});arrival.move({300,100});}
};
void lock_dodge_and_reload(){
    FixtureRules rules;rules.covered=4;rules.denied=5;
    Scenario w,restarted;
    Battle battle;assert(cast(battle,w.troll,w.player,1050));
    auto views=w.views();assert(battle.step(1,views,rules));
    auto before=battle.view(w.troll.f.ref);assert(before.cast.active&&before.cast.fixed_aim);
    assert(before.cast.fixed_aim.aim==(Point{300,0})&&before.cast.finish_tick==13);
    assert(before.cast.target==w.troll.f.ref);
    assert(battle.events().size()==1&&battle.events().front().kind==EventKind::cast_start&&
           battle.events().front().target==w.player.f.ref);
    // Native world positions change while cast coordinates remain fixed.
    w.move();restarted.move();views=w.views();
    Battle twin;auto second_views=restarted.views();
    const auto saved=battle.checkpoint();
    assert(twin.restore(saved,second_views,rules)&&twin.checkpoint()==saved);
    // Invalid geometry cannot partly mutate a valid restored battle.
    auto damaged=saved;auto pos=damaged.find("AIM 1 600 150");assert(pos!=std::string::npos);
    damaged.replace(pos,5,"AIM 255");
    assert(!twin.restore(damaged,second_views,rules)&&twin.checkpoint()==saved);
    for(uint64_t t=2;t<=13;++t){
        assert(battle.step(t,views,rules)&&twin.step(t,second_views,rules));
        assert(battle.checkpoint()==twin.checkpoint());
        assert(w.player.hp==restarted.player.hp&&w.arrival.hp==restarted.arrival.hp);
        assert(w.player.hp==100&&w.cross_space.hp==100&&w.behind.hp==100&&w.protected_one.hp==100);
        if(t<13)assert(hits(battle)==0&&w.arrival.hp==100);
    }
    assert(w.arrival.hp==75&&hits(battle,w.arrival.f.ref)==1&&hits(battle)==1);
    assert(!battle.view(w.troll.f.ref).cast.active);
    assert(battle.step(14,views,rules)&&w.arrival.hp==75&&hits(battle)==0);
}
void staying_retiring_and_cancel(){
    FixtureRules rules;
    Scenario w;Battle stays;auto v=w.views();
    assert(cast(stays,w.troll,w.player,1050));
    for(uint64_t t=1;t<=13;++t)assert(stays.step(t,v,rules));
    assert(w.player.hp==75&&hits(stays,w.player.f.ref)==1);
    // The chosen aim's life can disappear; the locked area is still real.
    Scenario x;Battle retiring;auto xviews=x.views();
    assert(cast(retiring,x.troll,x.player,1050)&&retiring.step(1,xviews,rules));
    retiring.retire(x.player.f.ref);
    ++x.player.f.ref.life;x.player.move({600,0});x.arrival.move({300,100});
    xviews=x.views();assert(retiring.view(x.troll.f.ref).cast.fixed_aim);
    for(uint64_t t=2;t<=13;++t)assert(retiring.step(t,xviews,rules));
    assert(x.player.hp==100&&x.arrival.hp==75);
    Scenario y;Battle cancel;auto yviews=y.views();
    assert(cast(cancel,y.troll,y.player,1050)&&cancel.step(1,yviews,rules));
    y.troll.f.moving=true;yviews=y.views();assert(cancel.step(2,yviews,rules));
    assert(!cancel.view(y.troll.f.ref).cast.active&&cancel.view(y.troll.f.ref).cast.fixed_aim.empty());
    for(uint64_t t=3;t<=13;++t)assert(cancel.step(t,yviews,rules));
    assert(y.player.hp==100);
}
void npc_dodge_frozen_area(){
    struct OpenGround final:ai::Ground{
        bool clear(uint32_t,ai::Point)const override{return true;}
        bool reachable(uint32_t,ai::Point,ai::Point)const override{return true;}
        bool protected_zone(uint32_t,ai::Point)const override{return false;}
    } ground;
    FixtureRules rules;Scenario w;
    Battle battle;auto fv=w.views();
    assert(cast(battle,w.troll,w.player,1050)&&battle.step(1,fv,rules));
    w.move(); // only arriving NPC now occupies original locked circle
    ai::Unit caster{},escaped{},arrival{};
    caster.fighter=w.troll.f;caster.state=battle.view(w.troll.f.ref);
    escaped.fighter=w.player.f;arrival.fighter=w.arrival.f;arrival.speed=460;
    std::vector<ai::Unit> actors{caster,escaped,arrival};
    ai::SenseIndex senses(actors);
    ai::Context context{2,52,senses,rules,ground};
    ai::Point goal{};
    assert(!ai::detail::dodge(escaped,context,goal));
    assert(ai::detail::dodge(arrival,context,goal));
    auto locked=spatial::expand(caster.state.cast.fixed_aim,TargetMode::enemy_area,
                                caster.fighter.ref,caster.state.cast.finish_tick);
    assert(spatial::contains(locked,spatial::at(arrival.fighter)));
    assert(!spatial::contains(locked,{goal.x,goal.y}));
    assert(w.arrival.hp==100); // decision only; no extra AI dodge stat or immunity
}
void directional_resolver(){
    FixtureRules rules;
    for(auto id:{9001u,9002u}){
        Unit caster(Kind::creature,80,{0,0}),aim(Kind::player,1,{300,0});
        Unit inside(Kind::npc,2,{300,90}),outside(Kind::npc,3,{300,400}),back(Kind::npc,4,{-100,0});
        Battle b;std::vector<FighterView> v{caster.f,aim.f,inside.f,outside.f,back.f};
        assert(cast(b,caster,aim,id)&&b.step(1,v,rules));
        aim.move({500,500});v={caster.f,aim.f,inside.f,outside.f,back.f};
        for(uint64_t tick=2;tick<=13;++tick)assert(b.step(tick,v,rules));
        assert(hits(b)==1&&hits(b,inside.f.ref)==1&&inside.hp==75);
        assert(aim.hp==100&&outside.hp==100&&back.hp==100);
    }
}
}
int main(){
    lock_dodge_and_reload();staying_retiring_and_cancel();directional_resolver();npc_dodge_frozen_area();
    std::cout<<"Battle spatial: actual troll skill 1050, dodge/entry/retirement, checkpoint roundtrip + corrupt rejection, directed shape impacts.\n";
}
