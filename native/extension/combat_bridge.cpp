#include "world_bridge.hpp"
#include "../combat/classes.hpp"
#include <algorithm>
#include "../combat/ai.hpp"
#include "../encounter/boss.hpp"
#include <map>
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
    const auto units=world_.fight_units();std::map<mmo::combat::Ref,const FighterRead*> nearby;
    const auto space=world_.combat_space(a);
    for(const auto&unit:units){
        if(unit.space==space&&mmo::distance(a.pos,unit.pos)<=48.)nearby.emplace(unit.ref,&unit);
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
    Array visuals;
    for(const auto&e:world_.fight_events()){
        if(e.kind<EventKind::cast_start||e.kind>EventKind::death)continue;
        auto src=nearby.find(e.source),dst=nearby.find(e.target);
        if(src==nearby.end()||dst==nearby.end())continue;
        auto* from=src->second;auto* to=dst->second;Dictionary fx;
        fx["id"]=int64_t(e.id);fx["tick"]=int64_t(e.tick);fx["serial"]=int64_t(e.serial);
        fx["kind"]=int(e.kind);fx["ability"]=int64_t(e.ability);fx["effect"]=int(e.effect);fx["amount"]=e.amount;
        fx["source_id"]=int64_t(e.source.id);fx["source_kind"]=int(e.source.kind);fx["source_life"]=int64_t(e.source.life);
        fx["target_id"]=int64_t(e.target.id);fx["target_kind"]=int(e.target.kind);fx["target_life"]=int64_t(e.target.life);
        fx["source_pos"]=Vector2(from->pos.x,from->pos.y);fx["target_pos"]=Vector2(to->pos.x,to->pos.y);
        fx["source_job"]=from->job;fx["space"]=int64_t(space);
        const auto* def=class_ability(e.ability);if(!def)def=ai::monster_ability(e.ability);
        if(!def)def=mmo::encounter::boss::ability(e.ability);
        int ticks=def?def->cast_ticks:0;if(!ticks&&e.kind==EventKind::cast_start){
            const auto v2=world_.fight_view(e.source);if(v2.cast.active&&v2.cast.serial==e.serial)ticks=left(v2.cast.finish_tick,e.tick);
        }
        fx["cast_ticks"]=ticks;visuals.append(fx);
    }
    d["visuals"]=visuals;
    // Current native active state, not the ephemeral cast_start event. A
    // midcast load or nearby arrival sees the warning without replaying hits.
    Array warnings;
    for(const auto&[ref,unit]:nearby){
        if(ref.kind!=Kind::creature||!unit->alive)continue;
        auto warning=mmo::encounter::boss::telegraph(ref,world_.fight_view(ref),now);
        if(!warning)continue;
        Dictionary show;show["source_id"]=int64_t(ref.id);show["source_life"]=int64_t(ref.life);
        show["skill"]=int64_t(warning.skill);show["phase"]=int(warning.cast_phase);
        show["radius_centi"]=warning.radius_centi;show["cast_ticks"]=warning.cast_ticks;
        show["finish_tick"]=int64_t(warning.finish_tick);show["name"]=String::utf8(warning.name_ru);
        show["pos"]=Vector2(unit->pos.x,unit->pos.y);show["space"]=int64_t(unit->space);
        warnings.append(show);
    }
    d["boss_warnings"]=warnings;
    // Presentation only: live pending shapes are read from authoritative
    // combat state (not event target positions and not target sprite motion).
    Array telegraphs;
    for(const auto& [ref,unit]:nearby){
        const auto pending=world_.fight_view(ref).cast;
        const auto& aim=pending.fixed_aim;
        if(!pending.active||!aim||aim.space!=space||pending.finish_tick<=now)continue;
        Dictionary shape;
        shape["shape"]=int(aim.shape);shape["space"]=int64_t(aim.space);
        shape["origin"]=Vector2(aim.origin.x/100.,aim.origin.y/100.);
        shape["aim"]=Vector2(aim.aim.x/100.,aim.aim.y/100.);
        shape["range_centi"]=aim.range_centi;shape["radius_centi"]=aim.radius_centi;shape["slope_bp"]=aim.slope_bp;
        shape["start_tick"]=int64_t(aim.start_tick);shape["finish_tick"]=int64_t(pending.finish_tick);
        shape["source_kind"]=int(ref.kind);shape["source_id"]=int64_t(ref.id);shape["source_life"]=int64_t(ref.life);
        shape["serial"]=int64_t(pending.serial);shape["ability"]=int64_t(pending.ability);
        telegraphs.append(shape);
    }
    d["telegraphs"]=telegraphs;
    for(const auto&[key,drop]:world_.loot().drops()){
        if(drop.claimed||!drop.spec||drop.death.killer!=world_.owner(a)||drop.death.space!=world_.combat_space(a)||drop.expires<=now)continue;
        mmo::Vec pos{drop.death.x_centi*.01,drop.death.y_centi*.01};if(mmo::distance(a.pos,pos)>32)continue;
        auto*itemdef=mmo::items::definition(drop.spec.definition);if(!itemdef)continue;
        Dictionary g;g["id"]=int64_t(key.victim);g["life"]=int64_t(key.life);g["pos"]=Vector2(pos.x,pos.y);g["name"]=String::utf8(itemdef->name.c_str());g["qty"]=drop.spec.qty;ground.append(g);
    }
    d["events"]=events;d["drops"]=ground;return d;
}
}
