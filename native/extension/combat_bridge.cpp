#include "world_bridge.hpp"
#include "../combat/classes.hpp"
#include <algorithm>
namespace godot {
namespace {
using namespace mmo::combat;
Dictionary describe(const FighterRead&v){
    Dictionary d;d["kind"]=int(v.ref.kind);d["id"]=int64_t(v.ref.id);d["life"]=int64_t(v.ref.life);
    d["name"]=String::utf8(v.name.c_str());d["job"]=v.job;d["level"]=v.level;d["hp"]=v.hp;
    d["max_hp"]=v.max_hp;d["mp"]=v.resource;d["max_mp"]=v.max_resource;d["space"]=int64_t(v.space);
    d["pos"]=Vector2(v.pos.x,v.pos.y);return d;
}
int left(uint64_t due,uint64_t now){return due<=now?0:int(std::min<uint64_t>(INT32_MAX,due-now));}
}
bool WorldBridge::combat_select(Vector2 p){return started_&&world_.select_at({p.x,p.y});}
bool WorldBridge::combat_cycle(){return started_&&world_.cycle_target();}
bool WorldBridge::combat_auto(){return started_&&world_.toggle_auto();}
bool WorldBridge::combat_cast(int skill){return started_&&skill>0&&world_.cast_skill(uint32_t(skill));}
int WorldBridge::loot_claim(int id,int life){
    if(!started_||id<=0||life<=0)return int(mmo::items::LootCode::invalid);
    return int(world_.claim_loot({uint32_t(id),uint32_t(life)}).code);
}
Dictionary WorldBridge::combat_state()const{
    Dictionary d;if(!started_)return d;
    auto own=world_.player_ref();auto now=world_.tick_count();auto v=world_.fight_view(own);auto&a=world_.people()[0];auto st=mmo::stats(a);
    for(const auto&unit:world_.fight_units()){
        if(unit.ref==own){auto me=describe(unit);me["name"]=player_name();d["player"]=me;}
        if(unit.ref==v.selected)d["target"]=describe(unit);
    }
    d["auto"]=bool(v.auto_target);
    if(v.cast.active){auto*c=class_skill(v.cast.ability);Dictionary cast;cast["name"]=String::utf8(c?c->name_ru:"Автоатака");cast["left_ticks"]=left(v.cast.finish_tick,now);d["cast"]=cast;}
    Array skills;
    if(auto* ids=class_skill_ids(uint8_t(a.job)))for(auto id:*ids){
        auto*c=class_skill(id);const auto&def=c->ability;uint64_t due=v.gcd_ready;
        for(auto cd:v.cooldowns)if(cd.ability==id)due=std::max(due,cd.ready);
        int cost=int((int64_t(st.energy)*def.cost_bp+9999)/10000);
        Dictionary s;s["id"]=int64_t(id);s["name"]=String::utf8(c->name_ru);s["detail"]=String::utf8(c->detail_ru);s["unlock_level"]=def.level;
        s["cost"]=cost;s["remaining_ticks"]=left(due,now);s["enabled"]=a.hp>0&&a.energy>=cost&&!v.cast.active;s["target_mode"]=int(def.target);skills.append(s);
    }d["skills"]=skills;Array events,ground;
    for(const auto&e:world_.fight_events())if(e.source==own||e.target==own){
        Dictionary ev;ev["id"]=int64_t(e.id);ev["kind"]=int(e.kind);ev["amount"]=e.amount;ev["reason"]=int(e.reason);ev["ability"]=int64_t(e.ability);ev["outgoing"]=e.source==own;events.append(ev);
    }
    for(const auto&[key,drop]:world_.loot().drops()){
        if(drop.claimed||!drop.spec||drop.death.killer!=world_.owner(a)||drop.death.space!=world_.combat_space(a)||drop.expires<=now)continue;
        mmo::Vec pos{drop.death.x_centi*.01,drop.death.y_centi*.01};if(mmo::distance(a.pos,pos)>32)continue;
        auto*itemdef=mmo::items::definition(drop.spec.definition);if(!itemdef)continue;
        Dictionary g;g["id"]=int64_t(key.victim);g["life"]=int64_t(key.life);g["pos"]=Vector2(pos.x,pos.y);g["name"]=String::utf8(itemdef->name.c_str());g["qty"]=drop.spec.qty;ground.append(g);
    }
    d["events"]=events;d["drops"]=ground;return d;
}
}
