#include "world_bridge.hpp"
namespace godot {
namespace {
using namespace mmo::arena;
Dictionary score_row(SourceId key,SourceId me,const ScoreTotals& score,uint64_t death,int delta){
    Dictionary row;row["sourceId"]=int64_t(key);row["actorId"]=key>profile_base?1:int(key);
    row["self"]=key==me;row["damage"]=int64_t(score.damage);row["healing"]=int64_t(score.healing);
    row["deaths"]=death?1:0;row["assists"]=0; // 1v1 has no teammate to assist
    row["eloDelta"]=delta;return row;
}
}
Dictionary WorldBridge::arena_state()const{
    Dictionary out;if(!started_)return out;auto s=world_.arena_status();const auto&me=world_.people()[0];
    out["available"]=true;out["atRegistrar"]=s.near_registration;out["canQueue"]=s.can_register;out["canCancel"]=s.in_queue;
    out["queued"]=s.in_queue;out["elo"]=s.ladder.elo;out["wins"]=int64_t(s.ladder.wins);out["losses"]=int64_t(s.ladder.losses);out["draws"]=int64_t(s.ladder.draws);
    if(s.in_queue){out["currentTick"]=int64_t(world_.tick_count());out["joinedTick"]=int64_t(world_.tick_count()-s.waited_ticks);}
    uint32_t space=world_.combat_space(me);out["space"]=int64_t(space);Dictionary actors;
    if(space){for(auto&a:world_.people())if(world_.combat_space(a)==space)actors[int(a.id)]=true;}out["actors"]=actors;
    out["origin"]=Vector2(mmo::arena::origin_x,mmo::arena::origin_y);out["width"]=mmo::arena::width;out["height"]=mmo::arena::height;
    if(s.in_match||s.pending_return){Dictionary match;match["id"]=int64_t(s.instance);match["phase"]=int(s.phase);
        match["opponentId"]=int64_t(s.opponent_ref.id);out["match"]=match;}
    if(s.report){
        const auto&r=*s.report;const auto&result=s.result;const auto own=world_.owner(me);
        Dictionary card;card["id"]=int64_t(r.instance);card["elapsedTicks"]=int64_t(r.elapsed_ticks);
        card["finished"]=result.outcome!=mmo::arena::Outcome::none;
        card["outcome"]=int(result.outcome);card["finishReason"]=int(result.reason);
        card["won"]=(result.outcome==mmo::arena::Outcome::a_win&&r.a==own)||
                     (result.outcome==mmo::arena::Outcome::b_win&&r.b==own);
        Array rows;
        auto a=score_row(r.a,own,r.a_score,result.death_a,result.delta_a);
        auto b=score_row(r.b,own,r.b_score,result.death_b,result.delta_b);
        rows.append(r.a==own?a:b);rows.append(r.a==own?b:a);card["rows"]=rows;
        out["scorecard"]=card;
    }
    return out;
}
bool WorldBridge::arena_join(){return started_&&world_.arena_enqueue(true)==mmo::arena::EnqueueCode::queued;}
bool WorldBridge::arena_cancel(){return started_&&world_.arena_cancel();}
}
