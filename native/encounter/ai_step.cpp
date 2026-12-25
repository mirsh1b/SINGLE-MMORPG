#include "rules.hpp"
#include <algorithm>
#include <set>
#include <map>

namespace mmo::encounter {
using namespace combat;
void Encounter::move_actor(World&w,Actor&a,ai::Decision d){
    auto r=actor_ref(w,a);
    for(auto&cmd:d.requests)battle_.submit(cmd);
    auto it=motion_.find(r);
    if(a.hp<=0){a.velocity={};return;}
    using ai::MoveMode;
    if(d.move==MoveMode::seek||d.move==MoveMode::evade||d.move==MoveMode::return_home){
        a.target=-1;a.visiting_room=false;a.room_seat=-1;a.leave_room_at=0;w.ledger_.stop_rest(a);
        if(controlled_path(w,a,d.goal))w.follow(a);else a.velocity={};
        a.intent=Intent::travel;return;
    }
    if(d.move==MoveMode::hold||space(w,a)!=0){if(d.desired_target)w.ledger_.stop_rest(a);a.velocity={};return;}
    // A genuine owned unclaimed corpse may be picked up only in physical reach.
    // Ranged winners walk to it; a full bag does not destroy or duplicate it.
    if(d.move==MoveMode::peaceful||d.move==MoveMode::trade){
        auto own=w.owner(a);
        for(auto&[key,drop]:loot_.drops()){
            if(drop.claimed||drop.death.killer!=own||drop.death.space!=space(w,a)||w.time_>drop.expires)continue;
            Vec p{drop.death.x_centi/100.,drop.death.y_centi/100.};
            if(distance(a.pos,p)<=1.5){
                auto result=loot_.claim(w.gear_,own,key,w.time_,centi(a.pos).x,centi(a.pos).y,space(w,a));
                if(result&&!result.replay)++a.actions;
                break;
            }
            if(controlled_path(w,a,centi(p))){w.follow(a);a.intent=Intent::travel;return;}
            break;
        }
    }
    if(it!=motion_.end()&&it->second.active){
        a.way.clear();a.cursor=0;a.target=-1;a.next_plan=w.time_;motion_.erase(it);
    }
    // Recover/trade/peaceful reuse actual city/rest/economy movement. No
    // simulated kill or XP is credited in this branch.
    if(d.move==MoveMode::peaceful&&w.arena_lobby_step(a))return;
    w.think(a);
}
void Encounter::move_creature(World&w,size_t index,ai::Decision d){
    auto&c=w.wildlife_.members_[index];auto& l=ensure(Kind::creature,c.id);
    Ref r{Kind::creature,c.id,l.generation};
    for(auto&cmd:d.requests)battle_.submit(cmd);
    using ai::MoveMode;
    if(l.hp<=0){c.walking=false;c.goal=c.pos;return;}
    const auto&den=w.wildlife_.dens_[c.den];const auto&profile=ai::profile(c.kind);
    auto it=motion_.find(r);
    if(d.move==MoveMode::patrol){
        if(it!=motion_.end()){motion_.erase(it);c.walking=false;c.goal=c.pos;}
        return; // the original Population step handles this one
    }
    c.walking=false;c.goal=c.pos;
    if(d.reached_home||brains_[r].phase==ai::Phase::recover){
        if(distance(c.pos,c.home)<=.26&&w.time_%10==0)
            l.hp=std::min(ai::monster_hp(c.kind,c.level),l.hp+std::max(1,ai::monster_hp(c.kind,c.level)/10));
    }
    if(d.move!=MoveMode::seek&&d.move!=MoveMode::evade&&d.move!=MoveMode::return_home)return;
    auto& m=motion_[r];Vec p=fine(d.goal);
    if(!m.active||ai::distance(m.goal,d.goal)>35||(m.cursor>=m.way.size()&&distance(c.pos,p)>.1&&w.time_>=m.retry)){
        m.active=true;m.goal=d.goal;m.retry=w.time_+5;m.way=w.combat_path(l.space,c.pos,p);m.cursor=0;
    }
    while(m.cursor<m.way.size()&&distance(c.pos,m.way[m.cursor])<.08)++m.cursor;
    if(m.cursor>=m.way.size())return;
    auto dir=m.way[m.cursor]-c.pos;double len=distance(dir,{});
    double step=d.speed/1000.*battle_.move_bp(r,w.time_)/10000.;
    if(step<=0||len<=0)return;
    auto next=w.combat_move(l.space,c.pos,dir*(step/std::max(step,len)));
    auto centre=Vec{den.x+.5,den.y+.5};
    double leash=std::min(profile.leash_cap,den.leash*100+profile.leash_bonus)/100.;
    if(distance(next,centre)>leash+.001||protected_city(w,next))return;
    if(distance(next,c.pos)>.001){
        if(std::abs(next.x-c.pos.x)>.001)c.facing=next.x>c.pos.x?1:-1;
        c.pos=next;c.goal=next;c.walking=true;
        if(distance(c.pos,m.way[m.cursor])<.005)++c.moves;
    }
}
void Encounter::prepare(World&w){
    respawn(w);
    auto fighter=views(w);
    std::vector<ai::Unit> units;units.reserve(fighter.size());
    const auto staff=w.staff_stations();
    for(size_t i=0;i<fighter.size();i++){
        ai::Unit u;u.fighter=fighter[i];u.state=battle_.view(u.fighter.ref);
        auto it=brains_.find(u.fighter.ref);
        if(it!=brains_.end()){u.phase=it->second.phase;u.desired_target=it->second.target;u.assist_leader=it->second.assist_leader;}
        if(i<w.people_.size()){
            auto&a=w.people_[i];u.speed=int(w.speed(a)*100);u.goods=w.material_count(a)+w.trade_gear_count(a)*6;
            u.assigned_service=std::any_of(staff.begin(),staff.end(),[&](auto&s){return s.actor_id==a.id&&s.on_duty(w.time_);});
            u.available_for_farm=!a.visiting_room&&!w.arena_lobby_busy(a)&&!w.market_goal_active(a.id);
            u.on_site_trip=a.target>=0;
            if(auto* ids=class_skill_ids(u.fighter.job))for(auto id:*ids)if(class_skill_unlocked(u.fighter.job,a.level,id))u.skills.push_back(id);
        }else{
            auto&c=w.wildlife_.members_[i-w.people_.size()];const auto&d=w.wildlife_.dens_[c.den];
            u.species=c.kind;u.den=c.den;u.home=centi(c.home);u.den_center=centi({d.x+.5,d.y+.5});u.roam=d.leash*100;
            u.speed=ai::profile(c.kind).speed;
        }
        units.push_back(std::move(u));
    }
    // Include hunters already walking to a creature, not just the crowd
    // within striking distance. Use the previous tick's intentions.
    std::map<Ref,unsigned> pursuing;
    for(size_t i=1;i<w.people_.size();++i){
        const auto&u=units[i];
        if(*u.fighter.hp>0&&u.desired_target.kind==Kind::creature&&u.phase==ai::Phase::chase)
            ++pursuing[u.desired_target];
    }
    for(size_t i=w.people_.size();i<units.size();++i){
        auto it=pursuing.find(units[i].fighter.ref);
        if(it!=pursuing.end())units[i].pursuers=it->second;
    }
    ai::SenseIndex senses(units);WorldRules rules(w);WorldGround ground(w);
    ai::Context context{w.time_,seed_,senses,rules,ground};
    // Read the same start-of-tick positions/status for all decisions.
    std::vector<ai::Decision> decisions(units.size());
    for(size_t i=1;i<units.size();i++){
        auto&u=units[i];
        if((u.fighter.ref.kind==Kind::creature&&u.fighter.space!=0)||*u.fighter.hp<=0){decisions[i].move=ai::MoveMode::hold;continue;}
        auto& brain=brains_[u.fighter.ref];
        decisions[i]=i<w.people_.size()?ai::npc_policy(brain,u,context):boss::mob_policy(brain,u,context);
    }
    w.traffic_.clear();
    for(size_t i=0;i<w.people_.size();++i)
        if(!fighter[i].space&&w.people_[i].hp>0)w.traffic_.add(w.people_[i]);
    for(size_t i=1;i<w.people_.size();i++)move_actor(w,w.people_[i],std::move(decisions[i]));
    std::set<uint32_t> blocked;
    std::map<uint32_t,int> multipliers;
    for(size_t i=0;i<w.wildlife_.members_.size();i++){
        auto&c=w.wildlife_.members_[i];auto&u=units[i+w.people_.size()];auto&d=decisions[i+w.people_.size()];
        if(*u.fighter.hp<=0||d.move!=ai::MoveMode::patrol)blocked.insert(c.id);
        else{auto bp=battle_.move_bp(u.fighter.ref,w.time_);if(bp<=0)blocked.insert(c.id);else if(bp!=10000)multipliers[c.id]=bp;}
        move_creature(w,i,std::move(d));
    }
    w.wildlife_.step(w.terrain_,w.time_,&blocked,&multipliers);
    player_chase(w);
}
}
