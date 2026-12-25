#pragma once
#include "battle.hpp"
#include "spatial.hpp"
#include <algorithm>
#include <limits>
#include <set>
#include <tuple>

namespace mmo::combat {
namespace detail {
inline bool valid_ref(Ref r){return bool(r)&&int(r.kind)>=int(Kind::player)&&int(r.kind)<=int(Kind::creature);}
inline int64_t dist2(const FighterView&a,const FighterView&b){auto x=int64_t(a.x_centi)-b.x_centi,y=int64_t(a.y_centi)-b.y_centi;return x*x+y*y;}
inline bool within(const FighterView&a,const FighterView&b,int range){return dist2(a,b)<=int64_t(range)*range;}
inline int scale(int base,int bp){return int(std::min<int64_t>(INT32_MAX/4,int64_t(base)*bp/10000));}
inline int cost(int base,int bp){return int((int64_t(base)*bp+9999)/10000);}
inline bool status(const Snapshot&s,EffectKind k,uint64_t tick){for(auto&e:s.effects)if(e.kind==k&&e.end_tick>tick)return true;return false;}
inline int magnitude(const Snapshot&s,EffectKind k,uint64_t tick){int v=0;for(auto&e:s.effects)if(e.kind==k&&e.end_tick>tick)v=std::max(v,e.bp);return v;}
inline spatial::Pattern spatial_pattern(const AbilityDef&a){
    return {a.spatial_shape,a.target,a.range_centi,a.radius_centi,a.spatial_slope_bp,a.max_targets};
}
inline bool valid_ability(const AbilityDef&a){
    return a.id>0&&(a.job<=3||a.job==255)&&a.level>=1&&a.range_centi>=0&&a.range_centi<=100000&&
        a.radius_centi>=0&&a.radius_centi<=100000&&a.max_targets>0&&a.max_targets<=64&&
        int(a.target)<=int(TargetMode::enemy_area)&&a.cost_bp>=0&&a.cost_bp<=10000&&
        a.damage_bp>=0&&a.damage_bp<=100000&&a.heal_bp>=0&&a.heal_bp<=100000&&
        int(a.effect)<=int(EffectKind::guard_once)&&int(a.second_effect)<=int(EffectKind::guard_once)&&
        a.effect_bp>=0&&a.effect_bp<=100000&&a.second_bp>=0&&a.second_bp<=100000&&
        (a.effect!=EffectKind::guard_once||(a.effect_ticks>0&&a.effect_bp>0&&a.effect_bp<=10000))&&
        (a.second_effect!=EffectKind::guard_once||(a.second_ticks>0&&a.second_bp>0&&a.second_bp<=10000))&&
        a.execute_below_bp>=0&&a.execute_below_bp<=10000&&a.execute_damage_bp>=0&&a.execute_damage_bp<=100000&&
        (a.execute_below_bp>0?(a.target==TargetMode::enemy&&a.damage_bp>0&&a.execute_damage_bp>=a.damage_bp):a.execute_damage_bp==0)&&
        (a.spatial_shape==spatial::Shape::none?a.spatial_slope_bp==0:spatial::valid(spatial_pattern(a)));
}
inline bool friendly(TargetMode mode){return mode==TargetMode::self||mode==TargetMode::friendly||mode==TargetMode::party_area;}
inline RejectReason check_target(const FighterView&s,const FighterView*t,const Rules&r,bool friendly,int range,bool check_distance=true){
    if(!t)return RejectReason::invalid_target;
    if(*t->hp<=0)return RejectReason::dead;
    if(s.space!=t->space)return RejectReason::wrong_space;
    if(!friendly&&s.ref==t->ref)return RejectReason::forbidden;
    if(s.ref!=t->ref&&!r.permission(s,*t,friendly))return RejectReason::forbidden;
    if(check_distance&&!within(s,*t,range))return RejectReason::out_of_range;
    if(s.ref!=t->ref&&!r.los(s,*t))return RejectReason::no_los;
    return RejectReason::none;
}
inline uint64_t ready(const Snapshot&s,SkillId id){for(auto&c:s.cooldowns)if(c.ability==id)return c.ready;return 0;}
inline void set_ready(Snapshot&s,SkillId id,uint64_t tick){for(auto&c:s.cooldowns)if(c.ability==id){c.ready=tick;return;}s.cooldowns.push_back({id,tick});}
inline bool view_valid(const FighterView&v){
    return valid_ref(v.ref)&&v.hp&&v.resource&&v.hp!=v.resource&&v.level>0&&v.level<=100000&&
      (v.job<=3||v.job==255)&&v.max_hp>0&&v.max_hp<=INT32_MAX/4&&v.max_resource>=0&&v.max_resource<=INT32_MAX/4&&
      *v.hp>=0&&*v.hp<=v.max_hp&&*v.resource>=0&&*v.resource<=v.max_resource&&
      v.base_damage>=0&&v.base_damage<=1000000&&v.armor>=0&&v.armor<=1000000&&
      v.reach_centi>=0&&v.reach_centi<=100000&&v.attack_ticks>0&&v.auto_windup<=v.attack_ticks&&
      v.auto_damage_bp>=0&&v.auto_damage_bp<=100000&&v.x_centi>=-1000000&&v.x_centi<=1000000&&v.y_centi>=-1000000&&v.y_centi<=1000000;
}
}
struct Battle::Frame {
    std::map<Ref,FighterView*> fighters;
    using Cell=std::tuple<uint32_t,int,int>;
    std::map<Cell,std::vector<FighterView*>> buckets;
    static constexpr int grid=800;
    static int cell(int n){return n>=0?n/grid:(n-grid+1)/grid;}
    FighterView* find(Ref r)const{auto it=fighters.find(r);return it==fighters.end()?nullptr:it->second;}
    bool init(std::vector<FighterView>&views){
        std::set<int*> resources;
        if(views.size()>100000)return false;
        for(auto&v:views){
            if(!detail::view_valid(v)||!fighters.emplace(v.ref,&v).second||
               !resources.insert(v.hp).second||!resources.insert(v.resource).second)return false;
        }
        for(auto [id,v]:fighters)buckets[{v->space,cell(v->x_centi),cell(v->y_centi)}].push_back(v);
        return true;
    }
    std::vector<FighterView*> nearby(const FighterView&c,int range)const{
        std::vector<FighterView*> out;
        for(int y=cell(c.y_centi-range);y<=cell(c.y_centi+range);y++)
            for(int x=cell(c.x_centi-range);x<=cell(c.x_centi+range);x++){
                auto it=buckets.find({c.space,x,y});
                if(it==buckets.end())continue;
                for(auto*v:it->second)if(detail::within(c,*v,range))out.push_back(v);
            }
        std::sort(out.begin(),out.end(),[&](auto*a,auto*b){auto aa=detail::dist2(c,*a),bb=detail::dist2(c,*b);return aa==bb?a->ref<b->ref:aa<bb;});
        return out;
    }
};
struct Battle::Impact {
    Ref source{},target{};
    SkillId skill=0;
    uint64_t serial=0;
    int base_damage=0,damage_bp=0,heal_bp=0;
    EffectKind effect=EffectKind::none,second=EffectKind::none;
    uint16_t duration=0,second_duration=0;
    int bp=0,second_bp=0;
    bool from_cast=true,interrupt_accepted=false;
    int raw_damage=0,raw_heal=0;
};
}
