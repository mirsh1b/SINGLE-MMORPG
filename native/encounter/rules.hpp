#pragma once
#include "../core/world.hpp"
#include "../combat/classes.hpp"
#include "boss.hpp"
#include <algorithm>
#include <cmath>
namespace mmo::encounter {
inline Vec fine(combat::ai::Point p){return {p.x/100.,p.y/100.};}
inline combat::ai::Point centi(Vec p){return {int32_t(std::lround(p.x*100)),int32_t(std::lround(p.y*100))};}
inline Vec fine(const combat::FighterView&v){return {v.x_centi/100.,v.y_centi/100.};}
inline bool protected_city(const World&w,Vec p){
    for(auto&s:w.terrain().landmarks())if(s.kind==SiteKind::town){auto q=local(s.x,s.y);if(std::abs(p.x-q.x)<=39&&std::abs(p.y-q.y)<=32)return true;}
    for(auto&r:w.terrain().interiors())if(r.contains(p.x,p.y))return true;
    return false;
}
struct WorldRules final:combat::Rules {
    const World&w;explicit WorldRules(const World& world):w(world){}
    const combat::AbilityDef* ability(combat::SkillId id)const override{
        if(auto*d=combat::class_ability(id))return d;
        if(auto*d=boss::ability(id))return d;
        return combat::ai::monster_ability(id);
    }
    bool permission(const combat::FighterView&a,const combat::FighterView&b,bool friendly)const override{
        using combat::Kind;
        if(a.space!=b.space)return false;
        if(a.ref==b.ref)return friendly;
        const bool am=a.ref.kind==Kind::creature,bm=b.ref.kind==Kind::creature;
        if(a.space)return !friendly&&!am&&!bm&&w.arena_owns_space(a.space,a.ref)&&w.arena_owns_space(b.space,b.ref); // arena match space unique to actual participant pair
        if(friendly)return am==bm;
        if(am==bm)return false; // overworld PvP gated until explicitly configured; arena handled above
        return !protected_city(w,fine(a))&&!protected_city(w,fine(b));
    }
    bool los(const combat::FighterView&a,const combat::FighterView&b)const override{
        return a.space==b.space&&w.combat_los(a.space,fine(a),fine(b));
    }
    bool equipment(const combat::FighterView&a,const combat::AbilityDef&d)const override{
        if(d.job!=3)return true;
        const auto owner=a.ref.kind==combat::Kind::player?items::profile(int(a.ref.id)-1):items::npc(a.ref.id);
        const auto& gear=w.gear();
        return gear.weapon_id(owner)!=0&&gear.weapon(owner)==items::Family::greatsword;
    }
    bool learned(const combat::FighterView&a,const combat::AbilityDef&d)const override{
        if(a.ref.kind!=combat::Kind::creature)return combat::class_skill_unlocked(a.job,a.level,d.id);
        for(auto&c:w.wildlife().living())if(c.id==a.ref.id){
            if(boss::phase_skill(d.id))return boss::learned(c.kind,*a.hp,a.max_hp,d.id);
            auto&m=combat::ai::profile(c.kind);return d.id==m.special||d.id==m.extra;
        }
        return false;
    }
};
struct WorldGround final:combat::ai::Ground {
    const World&w;explicit WorldGround(const World&world):w(world){}
    bool clear(uint32_t space,combat::ai::Point p)const override{return w.combat_clear(space,fine(p));}
    bool reachable(uint32_t space,combat::ai::Point a,combat::ai::Point b)const override{
        return !w.combat_path(space,fine(a),fine(b)).empty();
    }
    bool protected_zone(uint32_t space,combat::ai::Point p)const override{return space==0&&protected_city(w,fine(p));}
};
}
