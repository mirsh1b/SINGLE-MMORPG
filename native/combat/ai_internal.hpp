#pragma once
#include "ai.hpp"
#include "../characters/residents.hpp"
#include <algorithm>
#include <cmath>
namespace mmo::combat::ai::detail {
inline bool alive(const Unit& u){return u.fighter.ref&&u.fighter.hp&&*u.fighter.hp>0&&!u.state.dead;}
inline int pct(int n,int max){return max>0?std::clamp(n*100/max,0,100):100;}
inline int health(const Unit&u){return pct(u.fighter.hp?*u.fighter.hp:0,u.fighter.max_hp);}
inline int energy(const Unit&u){return pct(u.fighter.resource?*u.fighter.resource:0,u.fighter.max_resource);}
inline uint64_t ready(const Snapshot&s,SkillId id){for(auto&a:s.cooldowns)if(a.ability==id)return a.ready;return 0;}
inline bool has_effect(const Snapshot&s,EffectKind e,uint64_t t){for(auto&status:s.effects)if(status.kind==e&&status.end_tick>t)return true;return false;}
inline bool hostile(const Unit&a,const Unit&b,const Context&c){
    return alive(b)&&a.fighter.ref!=b.fighter.ref&&a.fighter.space==b.fighter.space&&
           c.rules.permission(a.fighter,b.fighter,false);
}
inline bool visible(const Unit&a,const Unit&b,const Context&c){return c.rules.los(a.fighter,b.fighter);}
inline int64_t threat_value(const Brain& b,Ref r){for(auto&t:b.threat)if(t.actor==r)return t.value;return 0;}
void request(Brain&,const Unit&,Decision&,CommandKind,Ref={},SkillId=0);
void stop_attacks(Brain&,const Unit&,Decision&,bool clear=true);
void engage(Brain&,const Unit&,const Unit&,Decision&,const Context&);
void initialize(Brain&,const Unit&,uint64_t);
bool attack_position(const Unit&,const Unit&,const Context&,int preferred,Point&);
Decision decide_npc(Brain&,const Unit&,const Context&,characters::PlaySkills);
bool dodge(const Unit&,const Context&,Point&,int delay=0);
bool ability_allowed(const Unit&,const Unit&,const Context&,const AbilityDef&);
bool choose_cast(Brain&,const Unit&,const Unit&,Decision&,const Context&,const AbilityDef&);
}
