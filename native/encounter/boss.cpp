#include "boss.hpp"

namespace mmo::encounter::boss {
using namespace combat;
namespace {
constexpr AbilityDef shockwave(SkillId id,int minimum_level,int radius,int cast,int cooldown,int damage,
                               EffectKind effect,int duration,int bp){
    AbilityDef d{};
    d.id=id;d.job=255;d.level=minimum_level;
    d.target=TargetMode::enemy_area;d.range_centi=0;d.radius_centi=radius;d.max_targets=8;
    d.cast_ticks=uint16_t(cast);d.cooldown_ticks=uint16_t(cooldown);d.gcd_ticks=8;
    d.damage_bp=damage;d.effect=effect;d.effect_ticks=uint16_t(duration);d.effect_bp=bp;
    d.moving_cast=false;d.interruptible=true;
    return d;
}
// A bigger warning is deliberately slower. Both use the shared resolver:
// eligible physical participants, current radius/LOS/space, max 8 targets,
// normal armor/guard/shield/interrupt/death rules. No bespoke HP edits.
constexpr auto ring=shockwave(fracture,60,340,22,130,16500,EffectKind::slow,30,2000);
constexpr auto core=shockwave(eruption,60,390,28,160,22500,EffectKind::vulnerability,45,1200);

// A per-decision view of the existing Rules, never passed to Battle::step.
// Reusing the AI's one casting policy also reuses its cooldown and movement
// decisions; swapping already-emitted requests would bypass those checks.
struct PhaseRules final:Rules {
    const Rules& rules;
    SkillId skill;
    PhaseRules(const Rules& r,SkillId s):rules(r),skill(s){}
    const AbilityDef* ability(SkillId id) const override{return rules.ability(id==slam?skill:id);}
    bool permission(const FighterView& a,const FighterView& b,bool friendly)const override{
        return rules.permission(a,b,friendly);
    }
    bool los(const FighterView& a,const FighterView& b)const override{return rules.los(a,b);}
    bool equipment(const FighterView& a,const AbilityDef& d)const override{return rules.equipment(a,d);}
    bool learned(const FighterView& a,const AbilityDef& d)const override{return rules.learned(a,d);}
};
}
bool is_sentinel(int species) noexcept {return species==basalt_sentinel_species;}
Phase phase(int hp,int max_hp) noexcept {
    if(hp<=0||max_hp<=0||hp>max_hp)return Phase::inactive;
    // Exact boundaries, no truncated ratio and no int32 overflow.
    int64_t n=int64_t(hp)*100;
    if(n<=int64_t(max_hp)*35)return Phase::overheated;
    if(n<=int64_t(max_hp)*70)return Phase::fractured;
    return Phase::armored;
}
SkillId assault(Phase p) noexcept {
    switch(p){
        case Phase::armored:return slam;
        case Phase::fractured:return fracture;
        case Phase::overheated:return eruption;
        default:return 0;
    }
}
bool phase_skill(SkillId id) noexcept{return id==slam||id==fracture||id==eruption;}
bool learned(int species,int hp,int max_hp,SkillId id) noexcept {
    return is_sentinel(species)&&phase_skill(id)&&assault(phase(hp,max_hp))==id;
}
const AbilityDef* ability(SkillId id) noexcept {
    if(id==fracture)return &ring;
    if(id==eruption)return &core;
    return nullptr;
}
const char* phase_name(Phase p) noexcept {
    switch(p){
        case Phase::armored:return "Базальтовая броня";
        case Phase::fractured:return "Трещины";
        case Phase::overheated:return "Расплавленное ядро";
        default:return "";
    }
}
Telegraph telegraph(Ref source,const Snapshot& snap,uint64_t tick){
    const auto& c=snap.cast;
    if(source.kind!=Kind::creature||!source||snap.dead||!c.active||c.automatic||
       c.target!=source||c.finish_tick<=tick||!phase_skill(c.ability))return {};
    const auto* d=ability(c.ability);
    if(!d)d=ai::monster_ability(c.ability);
    if(!d||d->target!=TargetMode::enemy_area||d->range_centi!=0)return {};
    const auto p=c.ability==slam?Phase::armored:c.ability==fracture?Phase::fractured:Phase::overheated;
    const char* name=c.ability==slam?"Базальтовый удар":c.ability==fracture?"Каменный разлом":"Извержение ядра";
    return {c.ability,p,d->radius_centi,d->cast_ticks,c.finish_tick,name};
}
ai::Decision mob_policy(ai::Brain& brain,const ai::Unit& unit,const ai::Context& context){
    if(!is_sentinel(unit.species)||!unit.fighter.hp)
        return ai::mob_policy(brain,unit,context);
    const auto id=assault(phase(*unit.fighter.hp,unit.fighter.max_hp));
    if(!id||id==slam)return ai::mob_policy(brain,unit,context);
    PhaseRules rules(context.rules,id);
    ai::Context adapted{context.tick,context.world_seed,context.senses,rules,context.ground};
    return ai::mob_policy(brain,unit,adapted);
}
}
