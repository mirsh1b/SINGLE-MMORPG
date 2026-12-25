#include "../../native/core/world.hpp"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <iostream>
#include <set>
using namespace mmo;
using namespace arena;
int main(){
    World w(8,52);assert(w.use_profile(0,Job::warrior));auto&a=w.player();
    const auto& rooms=w.terrain().interiors();
    auto r=std::find_if(rooms.begin(),rooms.end(),[](auto&v){return v.id==3;});
    assert(r!=rooms.end());
    Vec desk{r->stop_x+.5,r->stop_y+.5};
    assert(w.arena_enqueue(true)==EnqueueCode::invalid);
    assert(!w.combat_clear(17,spawn(false)));
    // Controlled fixture: a legitimate previously saved overworld position
    // just outside the reception. The actual subsequent route is unmodified.
    a.pos={r->door_x+.5,r->door_y+1.5};
    assert(w.terrain().clear(a.pos)&&distance(a.pos,desk)>1.6);
    assert(w.go_to(desk));
    for(int t=0;t<900&&distance(a.pos,desk)>.1;t++)w.tick();
    std::cout<<"Arrived "<<a.pos.x<<","<<a.pos.y<<" tick="<<w.tick_count()<<" desk "<<desk.x<<","<<desk.y<<std::endl;
    assert(distance(a.pos,desk)<.2&&w.arena_status().can_register);
    assert(w.arena_enqueue(false)==EnqueueCode::invalid);
    assert(w.arena_enqueue(true)==EnqueueCode::queued);
    assert(w.arena_cancel()&&!w.arena_cancel());
    a.hp-=3;a.energy-=5; // fixture: verify duel refills aren't free world healing
    const int hp=a.hp,mp=a.energy,xp=a.xp,gold=a.gold;const auto before=a.pos;
    const auto ref=w.player_ref();
    assert(w.arena_enqueue(true)==EnqueueCode::queued);
    for(int t=0;t<1795&&!w.arena_status().in_match;t++){
        w.tick();
        if(t%300==0)std::cerr<<"wait "<<t<<" queue "<<w.arena_status().in_queue<<" npc";
        if(t%300==0){for(auto& b:w.people())if(b.id>1)std::cerr<<" "<<b.id<<":"<<b.pos.x<<","<<b.pos.y<<" s"<<w.combat_space(b);std::cerr<<"\n";}
    }
    auto s=w.arena_status();
    std::cout<<"Joined instance "<<s.instance<<" opponent "<<s.opponent<<std::endl;
    assert(s.in_match&&s.instance!=0&&w.combat_space(a)==s.instance&&w.combat_clear(s.instance,a.pos));
    assert(w.arena_owns_space(s.instance,w.player_ref())&&w.arena_owns_space(s.instance,s.opponent_ref));
    assert(!w.arena_cancel());
    // Actual mid-match native save: roster projects neutral return state,
    // serialized private player and NPC positions reconstitute actual match.
    const auto queue=w.arena_checkpoint(), shared=w.shared_checkpoint(),
        player=w.arena_player_checkpoint(), battle=w.encounter_checkpoint();
    const auto projection=w.arena_player_projection();
    assert(w.terrain().clear(projection.pos)&&projection.hp==hp&&projection.energy==mp);
    World restored(8,52);
    assert(restored.restore_items(items::encode(w.gear())));
    assert(restored.use_profile(0,a.job));
    assert(restored.restore_arena(queue,false));
    assert(restored.restore_shared(shared));
    restored.player()=projection;
    assert(restored.restore_arena_player(player));
    assert(restored.restore_services(w.service_checkpoint()));
    assert(restored.restore_encounter(battle));
    assert(restored.arena_validate_restored());
    assert(restored.combat_space(restored.player())==s.instance);
    restored.arena_prepare();
    assert(restored.combat_space(restored.player())==0&&restored.arena_returns().empty());
    assert(restored.player().hp==hp&&restored.player().energy==mp);
    assert(distance(restored.player().pos,before)<.025&&restored.arena_status().ladder.elo==1000);
    assert(restored.arena_status().result.reason==FinishReason::restart);
    assert(!w.combat_clear(0,a.pos));
    uint32_t instance=s.instance;int hits=0,death=0;std::set<uint64_t> death_ids;
    const auto start_tick=w.tick_count();uint64_t own_damage=0,opponent_damage=0,own_heal=0,opponent_heal=0;
    const auto player_ref=w.player_ref(),opponent_ref=s.opponent_ref;
    assert(s.report&&s.report->elapsed_ticks==0);
    for(int t=0;t<1800&&w.combat_space(a)==instance;t++){
        auto view=w.fight_view(w.player_ref());
        for(auto&other:w.fight_units())if(other.ref==s.opponent_ref&&other.alive){
            if(w.combat_los(instance,a.pos,other.pos)&&!view.auto_target){
                if(w.select_at(other.pos))w.toggle_auto();
            }
            if(view.auto_target&&!view.cast.active&&t%15==0)w.cast_skill(101);
        }
        w.tick();
        for(auto&e:w.fight_events())if(e.source==s.opponent_ref||e.target==s.opponent_ref){
            if(e.kind==combat::EventKind::hit)++hits;
            if(e.kind==combat::EventKind::death){++death;assert(death_ids.insert(e.id).second);}
        }
        for(const auto&e:w.fight_events()){
            if(e.kind==combat::EventKind::hit&&e.source==player_ref&&e.target==opponent_ref)own_damage+=e.amount;
            if(e.kind==combat::EventKind::hit&&e.source==opponent_ref&&e.target==player_ref)opponent_damage+=e.amount;
            if(e.kind==combat::EventKind::heal&&e.source==player_ref&&e.target==player_ref)own_heal+=e.amount;
            if(e.kind==combat::EventKind::heal&&e.source==opponent_ref&&e.target==opponent_ref)opponent_heal+=e.amount;
        }
    }
    s=w.arena_status();
    std::cout<<"Completed hits="<<hits<<" deaths="<<death<<" elo="<<s.ladder.elo<<" outcome="<<int(s.result.outcome)<<std::endl;
    assert(w.combat_space(a)==0&&distance(a.pos,before)<.025&&a.hp==hp&&a.energy==mp);
    assert(a.xp==xp&&a.gold==gold&&hits>0);
    if(s.result.reason==FinishReason::double_ko){
        assert(death==2&&s.result.outcome==Outcome::draw&&s.ladder.draws==1&&s.ladder.elo==1000);
        assert(s.result.death_a&&s.result.death_b&&s.result.death_a!=s.result.death_b&&death_ids.count(s.result.death_a)&&death_ids.count(s.result.death_b));
        assert(s.result.delta_a==0&&s.result.delta_b==0&&w.player_ref().life>ref.life);
    }else{
        assert(s.result.reason==FinishReason::death&&death==1&&s.result.outcome!=Outcome::draw);
        assert(death_ids.count(s.result.death_a)+death_ids.count(s.result.death_b)==1);
    }
    assert(s.ladder.wins+s.ladder.losses+s.ladder.draws==1&&s.result.outcome!=Outcome::aborted);
    if(s.ladder.losses)assert(w.player_ref().life>ref.life);
    assert(s.report&&s.report->instance==instance&&s.report->elapsed_ticks==s.result.tick-start_tick);
    const auto& own=s.report->a==w.owner(a)?s.report->a_score:s.report->b_score;
    const auto& other=s.report->a==w.owner(a)?s.report->b_score:s.report->a_score;
    assert(own.damage==own_damage&&other.damage==opponent_damage&&own.healing==own_heal&&other.healing==opponent_heal);
    assert(own_damage+opponent_damage>0);
    // Completed report is still available after both returns and a save/load.
    World finished=w;const auto final=w.arena_checkpoint();
    assert(finished.restore_arena(final,true)&&finished.arena_checkpoint()==final&&finished.arena_validate_restored());
    auto report=finished.arena_status().report;
    assert(report&&report->instance==instance&&report->elapsed_ticks==s.report->elapsed_ticks);
    assert(report->a_score.damage==s.report->a_score.damage&&report->b_score.damage==s.report->b_score.damage);
    std::cout<<"AUTHORITATIVE SCORECARD damage="<<own.damage<<"/"<<other.damage<<" healing="<<own.healing<<"/"<<other.healing<<" ticks="<<s.report->elapsed_ticks<<std::endl;
    assert(!w.combat_clear(instance,spawn(false))&&w.arena_returns().empty());
    std::cout<<"ARENA WORLD actual route, voluntary NPC, Elo match, separate geometry, real combat event, exactly-once neutral return PASS\n";
}
