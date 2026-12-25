#include "rules.hpp"
#include <algorithm>
namespace mmo::encounter {
using namespace combat;
bool Encounter::select_at(World&w,Vec p){
    auto r=player_ref(w);auto& a=w.people_[0];if(a.hp<=0)return false;
    auto world_space=space(w,a);Ref chosen{};double best=.9;
    for(auto&v:read(w)){
        if(!v.alive||v.ref==r||v.space!=world_space||distance(a.pos,v.pos)>24||!w.combat_los(world_space,a.pos,v.pos))continue;
        double d=distance(v.pos,p);
        if(d<best||(d==best&&v.ref<chosen)){best=d;chosen=v.ref;}
    }
    if(!chosen)return false;
    if(player_command(w,CommandKind::Select,chosen)!=SubmitCode::queued)return false;
    pending_selection_=chosen;last_selected_tick_=w.time_;return true;
}
bool Encounter::cycle_target(World&w){
    auto& a=w.people_[0];if(a.hp<=0)return false;
    auto units=views(w);WorldRules rules(w);auto own=player_ref(w);
    auto self=std::find_if(units.begin(),units.end(),[&](auto&v){return v.ref==own;});if(self==units.end())return false;
    std::vector<std::pair<int64_t,Ref>> targets;
    for(auto&v:units){
        if(*v.hp<=0||v.ref==own||!rules.permission(*self,v,false)||!rules.los(*self,v))continue;
        int64_t dx=int64_t(v.x_centi)-self->x_centi,dy=int64_t(v.y_centi)-self->y_centi;auto dist=dx*dx+dy*dy;
        if(dist<=1200ll*1200)targets.push_back({dist,v.ref});
    }
    if(targets.empty())return false;
    std::sort(targets.begin(),targets.end());
    Ref selected=pending_selection_?pending_selection_:battle_.view(own).selected;
    size_t i=0;for(size_t n=0;n<targets.size();n++)if(targets[n].second==selected){i=(n+1)%targets.size();break;}
    if(player_command(w,CommandKind::Select,targets[i].second)!=SubmitCode::queued)return false;
    pending_selection_=targets[i].second;last_selected_tick_=w.time_;return true;
}
bool Encounter::toggle_auto(World&w){
    auto r=player_ref(w);if(w.people_[0].hp<=0)return false;
    auto s=battle_.view(r);
    Ref target=pending_selection_?pending_selection_:s.selected;
    if(s.auto_target&&s.auto_target==target)return player_command(w,CommandKind::AutoOff)==SubmitCode::queued;
    if(!target)return false;
    return player_command(w,CommandKind::AutoOn,target)==SubmitCode::queued;
}
bool Encounter::cast_skill(World&w,SkillId id){
    auto&a=w.people_[0];if(a.hp<=0)return false;
    const auto*d=class_ability(id);if(!d||!class_skill_unlocked(uint8_t(a.job),a.level,id))return false;
    auto own=player_ref(w);Ref target=pending_selection_?pending_selection_:battle_.view(own).selected;
    if(d->target==TargetMode::self||d->target==TargetMode::party_area||(d->target==TargetMode::enemy_area&&!d->range_centi))target=own;
    if(d->target==TargetMode::friendly){
        // An enemy selection should stay selected when a defensive spell
        // is used. Self-target convenience is input routing only; the same
        // native permission/range/LOS/resource rules decide whether it lands.
        if(!target)target=own;
        else if(target!=own){
            auto units=views(w);WorldRules rules(w);
            auto find=[&](Ref r){return std::find_if(units.begin(),units.end(),[&](const auto&u){return u.ref==r;});};
            auto actor=find(own),recipient=find(target);
            if(actor!=units.end()&&recipient!=units.end()&&!rules.permission(*actor,*recipient,true))
                target=own;
        }
    }
    if(!target)return false;
    return player_command(w,CommandKind::Cast,target,id)==SubmitCode::queued;
}
void Encounter::manual_move(World&w){
    auto r=player_ref(w);auto s=battle_.view(r);
    if(s.auto_target&&last_manual_tick_!=w.time_){player_command(w,CommandKind::AutoOff);last_manual_tick_=w.time_;}
    motion_.erase(r);
}
bool Encounter::controlled_path(World&w,Actor&a,ai::Point goal){
    auto r=actor_ref(w,a);auto& m=motion_[r];auto p=fine(goal);
    // A distant roaming target can change its attack position every five
    // ticks. Stay on the same road until a local correction is meaningful.
    if(a.id!=1&&m.active&&a.cursor<a.way.size()&&!space(w,a)&&
       distance(a.pos,p)>14&&ai::distance(m.goal,goal)<=400)return true;
    if(!m.active||ai::distance(m.goal,goal)>35||(a.cursor>=a.way.size()&&distance(a.pos,p)>.15&&w.time_>=m.retry)){
        m.active=true;m.goal=goal;m.retry=w.time_+5;
        auto path=w.combat_path(space(w,a),a.pos,p);
        if(path.empty()){a.way.clear();a.cursor=0;a.velocity={};return false;}
        a.way=std::move(path);a.cursor=0;
    }
    return a.cursor<a.way.size();
}
void Encounter::player_chase(World&w){
    auto&a=w.people_[0];auto r=player_ref(w);auto s=battle_.view(r);
    auto it=motion_.find(r);
    auto stop=[&](){if(it!=motion_.end()&&it->second.active){a.way.clear();a.cursor=0;motion_.erase(it);}a.velocity={};};
    if(a.hp<=0||distance(w.command_.direction,{})>0)return;
    if(!s.auto_target){if(it!=motion_.end())stop();return;}
    if(s.cast.active){stop();return;}
    FighterRead target;bool found=false;
    for(auto&v:read(w))if(v.ref==s.auto_target&&v.alive&&v.space==space(w,a)){target=v;found=true;break;}
    if(!found){stop();return;}
    double d=distance(a.pos,target.pos),reach=stats(a).reach;
    if(d<=reach&&w.combat_los(space(w,a),a.pos,target.pos)){stop();return;}
    if(d>24){stop();player_command(w,CommandKind::AutoOff);return;}
    if(w.ledger_.account(a.id).rest_station)w.ledger_.stop_rest(a);
    controlled_path(w,a,centi(target.pos));
}
}
