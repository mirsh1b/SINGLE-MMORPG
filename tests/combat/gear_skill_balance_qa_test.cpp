#include "../../native/core/world.hpp"
#include "../../native/combat/battle.hpp"
#include "../../native/combat/classes.hpp"
#include <cassert>
#include <cmath>
#include <iostream>
#include <vector>
using namespace mmo;
using namespace mmo::combat;
namespace {
using namespace mmo::items;
enum Outfit {starter,weapon_upgrade,full_upgrade};
// Closed, symmetric, flat arena fixture. The real ledger issues and equips
// legal class/level items; Actor stats and class catalogue are actual code.
// This measures a defined policy matchup, not global PvP win probabilities.
struct Fighter {
    Ledger gear;OwnerId owner;Actor a;FighterView view;uint64_t serial=0;
    int score=0;
    Fighter(Ref ref,int job,int level,Outfit outfit,int x):owner(ref.kind==Kind::player?profile(0):npc(ref.id)){
        a.id=ref.id;a.job=Job(job);a.level=level;
        assert(gear.create_owner(owner,job));
        if(outfit!=starter){
            const int grade=outfit==full_upgrade?3:2;
            for(int slot=0;slot<int(EquipSlot::accessory)+1;++slot){
                if(outfit==weapon_upgrade&&slot!=int(EquipSlot::main_hand))continue;
                const Definition* choice=nullptr;
                for(const auto&d:catalog())if(d.grade==grade&&int(d.slot)==slot&&class_ok(d,job,level)){choice=&d;break;}
                if(!choice)continue;
                if(slot==int(EquipSlot::off_hand)&&gear.weapon_id(owner)&&definition(gear.item(gear.weapon_id(owner))->definition)->two_handed)continue;
                auto affix=slot==int(EquipSlot::main_hand)?Affix{AffixKind::damage,grade}:
                    slot==int(EquipSlot::accessory)?Affix{AffixKind::hp,grade*3}:Affix{AffixKind::armor,grade};
                auto id=gear.grant(owner,choice->id,Quality::rare,1,{{affix,{}}});assert(id);
                assert(gear.request(owner,job,level,{Action::equip,id,gear.item(id)->slot,slot,1,gear.next_serial(owner),gear.inventory(owner)->revision}));
            }
        }
        assert(gear.valid());a.equipment=gear.equipment_stats(owner);score=gear.gear_score(owner);
        auto st=stats(a);a.hp=st.hp;a.energy=st.energy;
        view.ref=ref;view.space=1;view.x_centi=x;view.job=uint8_t(job);view.level=level;view.hp=&a.hp;view.resource=&a.energy;
        view.max_hp=st.hp;view.max_resource=st.energy;view.base_damage=st.damage;view.armor=a.equipment.armor;view.reach_centi=int(std::lround(st.reach*100));
        auto* basic=class_auto(uint8_t(job));assert(basic);view.attack_ticks=basic->interval_ticks;view.auto_windup=basic->windup_ticks;view.auto_damage_bp=basic->damage_bp;
        view.stats_revision=1;
    }
};
struct ArenaRules final:Rules {
    const Fighter&one;const Fighter&two;
    ArenaRules(const Fighter&a,const Fighter&b):one(a),two(b){}
    const AbilityDef*ability(SkillId id)const override{return class_ability(id);}
    bool permission(const FighterView&a,const FighterView&b,bool friendly)const override{return friendly?a.ref==b.ref:a.ref!=b.ref;}
    bool los(const FighterView&,const FighterView&)const override{return true;}
    bool learned(const FighterView&v,const AbilityDef&d)const override{return class_skill_unlocked(v.job,v.level,d.id);}
    bool equipment(const FighterView&v,const AbilityDef&)const override{
        const Fighter&f=v.ref==one.view.ref?one:two;
        auto id=f.gear.weapon_id(f.owner);auto*item=f.gear.item(id);return item&&class_ok(*definition(item->definition),v.job,v.level);
    }
};
void send(Battle&battle,Fighter&s,CommandKind kind,Ref target={},SkillId id=0){
    assert(battle.submit({s.view.ref,target,++s.serial,kind,id})==SubmitCode::queued);
}
bool available(const Fighter&s,const Snapshot&state,SkillId id,uint64_t tick){
    auto*d=class_ability(id);if(!d||s.a.level<d->level||s.a.energy<(s.view.max_resource*d->cost_bp+9999)/10000||tick<state.gcd_ready)return false;
    for(auto&c:state.cooldowns)if(c.ability==id&&tick<c.ready)return false;
    return true;
}
SkillId primary(const Fighter&f){
    auto*ids=class_skill_ids(f.view.job);assert(ids);
    for(auto id:*ids){auto*d=class_ability(id);if(d->damage_bp>0&&d->target==TargetMode::enemy)return id;}
    assert(false);return 0;
}
void policy(Battle&battle,Fighter&s,Fighter&t,uint64_t tick,bool tactical){
    auto state=battle.view(s.view.ref),opponent=battle.view(t.view.ref);
    if(tactical&&s.view.job==1&&opponent.cast.active&&!opponent.cast.automatic){
        const SkillId interrupt=204;const auto*d=class_ability(interrupt);
        if(d&&opponent.cast.finish_tick>=tick+d->cast_ticks&&available(s,state,interrupt,tick)&&(!state.cast.active||state.cast.automatic)){
            if(state.auto_target)send(battle,s,CommandKind::AutoOff);
            send(battle,s,CommandKind::Cast,t.view.ref,interrupt);return;
        }
    }
    if(!state.auto_target&&!state.cast.active)send(battle,s,CommandKind::AutoOn,t.view.ref);
    // Identical baseline: use initial damaging ability whenever legal; auto
    // otherwise. Tactical ranger reserves the shared cooldown for interrupt
    // while the enemy has enough resource to begin another fire spell.
    if(state.cast.active)return;
    auto id=primary(s);
    const bool reserve_interrupt=tactical&&s.view.job==1&&t.a.energy>=t.view.max_resource/8&&available(s,state,204,tick);
    if(!reserve_interrupt&&available(s,state,id,tick))send(battle,s,CommandKind::Cast,t.view.ref,id);
}
struct Result {int win=0,hp_a=0,hp_b=0,score_a=0,score_b=0,interrupts=0;uint64_t ticks=0;};
Result duel(int aj,int bj,int level,Outfit ao,Outfit bo,bool tactical){
    Fighter a({Kind::player,1,1},aj,level,ao,0),b({Kind::npc,2,1},bj,level,bo,100);
    ArenaRules rules(a,b);Battle battle;std::vector<FighterView> views{a.view,b.view};
    Result out;out.score_a=a.score;out.score_b=b.score;
    for(uint64_t tick=1;tick<=6000;++tick){
        policy(battle,a,b,tick,tactical);policy(battle,b,a,tick,false);
        assert(battle.step(tick,views,rules));
        for(const auto&e:battle.events())if(e.kind==EventKind::cast_cancel&&e.source==b.view.ref&&e.reason==RejectReason::interrupted)++out.interrupts;
        out.ticks=tick;
        if(a.a.hp==0||b.a.hp==0)break;
    }
    out.hp_a=a.a.hp;out.hp_b=b.a.hp;
    out.win=a.a.hp>0&&b.a.hp==0?1:a.a.hp==0&&b.a.hp>0?-1:0;
    return out;
}
} // namespace
int main(){
    int classes=0;while(classes<4&&class_auto(uint8_t(classes)))++classes;assert(classes>=3);
    int wins=0,losses=0,draws=0;
    for(int weak=0;weak<classes;++weak)for(int geared=0;geared<classes;++geared){
        auto o=duel(weak,geared,25,starter,full_upgrade,false);
        assert(o.score_b>o.score_a);
        if(weak==geared)assert(o.win==-1); // better gear in the SAME class and policy
        wins+=o.win==-1;losses+=o.win==1;draws+=o.win==0;
        std::cout<<"Gear-heavy equal policy L25: low class="<<weak<<" GS="<<o.score_a<<", equipped class="<<geared<<" GS="<<o.score_b
                 <<", remaining HP "<<o.hp_a<<"/"<<o.hp_b<<", ticks="<<o.ticks<<"\n";
    }
    assert(wins>losses+draws);
    int modest_wins=0,modest_losses=0,modest_draws=0;
    for(int weak=0;weak<classes;++weak)for(int geared=0;geared<classes;++geared){
        auto o=duel(weak,geared,25,starter,weapon_upgrade,false);
        assert(o.score_b>o.score_a);
        if(weak==geared)assert(o.win!=1); // same class/commands: an upgrade cannot disadvantage its wearer
        modest_wins+=o.win==-1;modest_losses+=o.win==1;modest_draws+=o.win==0;
        std::cout<<"Modest gear equal policy L25 (one grade2 rare weapon): low class="<<weak<<" GS="<<o.score_a
                 <<", equipped class="<<geared<<" GS="<<o.score_b<<", HP "<<o.hp_a<<"/"<<o.hp_b<<", ticks="<<o.ticks<<"\n";
    }
    std::cout<<"Modestly better gear wins/losses/draws under same defined policy "<<modest_wins<<"/"<<modest_losses<<"/"<<modest_draws
             <<" (measured separately from full gear; no universal guarantee).\n";
    bool upset=false;
    for(int level:{10,25,40,60,80}){
        auto naive=duel(1,2,level,starter,weapon_upgrade,false);
        auto smart=duel(1,2,level,starter,weapon_upgrade,true);
        assert(naive.score_b>naive.score_a&&smart.score_b==naive.score_b&&smart.score_a==naive.score_a);
        std::cout<<"Timing specimen L"<<level<<" weaker ranger vs upgraded mage, GS "<<smart.score_a<<" vs "<<smart.score_b
                 <<": equal-policy outcome="<<naive.win<<" tactical outcome="<<smart.win<<" interrupts="<<smart.interrupts
                 <<", HP "<<smart.hp_a<<"/"<<smart.hp_b<<"\n";
        if(naive.win==-1&&smart.win==1&&smart.interrupts>0)upset=true;
    }
    std::cout<<"Measured better gear wins/losses/draws under same defined policy "<<wins<<"/"<<losses<<"/"<<draws
             <<"; skill timing can overturn the same gear disadvantage="<<upset<<" (controlled arena fixture, not population PvP balance).\n";
    assert(upset);
}
