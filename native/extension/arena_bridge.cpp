#include "world_bridge.hpp"
namespace godot {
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
    return out;
}
bool WorldBridge::arena_join(){return started_&&world_.arena_enqueue(true)==mmo::arena::EnqueueCode::queued;}
bool WorldBridge::arena_cancel(){return started_&&world_.arena_cancel();}
}
