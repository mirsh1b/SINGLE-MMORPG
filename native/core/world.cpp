#include "world.hpp"
#include "birthplace.hpp"
#include "../characters/residents.hpp"
#include "../combat/classes.hpp"
#include "../combat/personality.hpp"
#include <algorithm>
#include <cmath>
#include <limits>
namespace mmo {
Stats stats(Job j,int level){
    level=std::max(level,1);
    switch(j){
    case Job::warrior:return {120+10*(level-1),60+4*(level-1),15+2*level,3.8,1.3};
    case Job::ranger:return {90+8*(level-1),85+5*(level-1),12+2*level,4.6,4.6};
    case Job::mage:return {70+7*(level-1),120+8*(level-1),19+3*level,4.0,5.2};
    case Job::greatsword:return {100+9*(level-1),75+5*(level-1),19+3*level,3.8,1.8};
    }return {};
}
World::World(int npcs,uint32_t seed,bool starter_layout):terrain_(starter_layout),wildlife_(terrain_,seed),encounter_(seed),seed_(seed){
    npcs=std::clamp(npcs,0,1999);people_.reserve(npcs+1);
    for(int i=0;i<=npcs;++i){
        Actor a;a.id=i+1;a.job=Job(i%3);
        if(starter_layout&&i>0){
            auto*r=characters::resident(a.id);a.job=Job(r->job);
            a.pos={r->birth_x+.5,r->birth_y+.5};
        }else a.pos=birthplace(terrain_,people_,i,seed);
        auto s=stats(a);a.hp=s.hp;a.energy=s.energy;
        a.next_plan=uint64_t(i%37);people_.push_back(std::move(a));
    }
    for(size_t i=1;i<people_.size();i++){auto& a=people_[i];gear_.create_owner(items::npc(a.id),int(a.job));sync_equipment(a);}
    start_services();
    start_market();
    encounter_.initialize(*this);
}
void World::command(Command c){
    command_=c;if(distance(c.direction,{})>0){encounter_.manual_move(*this);ledger_.stop_rest(people_[0]);people_[0].way.clear();people_[0].cursor=0;}
}
void World::select(Job j){
    Actor&a=people_[0];a.job=j;auto s=stats(j,a.level);a.hp=s.hp;a.energy=s.energy;
}
bool World::go_to(Vec p){
    auto&a=people_[0];
    if(a.hp<=0||!combat_clear(combat_space(a),p))return false;
    auto path=combat_path(combat_space(a),a.pos,p);if(path.empty())return false;
    encounter_.manual_move(*this);ledger_.stop_rest(a);a.way=std::move(path);a.cursor=0;command_.direction={};return true;
}
bool World::technique(Actor&a){
    // Everyone operates under this identical stamina/cooldown contract.
    constexpr int duration[]={20,32,25,20};constexpr int cost[]={8,7,10,9};
    int j=int(a.job);if(a.hp<=0||encounter_.move_bp(encounter_.actor_ref(*this,a),time_)==0||time_<a.ready_at||a.energy<cost[j])return false;
    a.energy-=cost[j];a.swift_until=time_+duration[j];a.ready_at=time_+150;return true;
}
double World::speed(const Actor&a)const{
    constexpr double bonus[]={1.75,1.42,1.60,1.55};
    return stats(a).speed*(time_<a.swift_until?bonus[int(a.job)]:1.);
}
void World::move(Actor&a,Vec d){
    const double length=distance(d,{});if(length>1)d=d*(1/length);
    const int bp=a.hp>0?encounter_.move_bp(encounter_.actor_ref(*this,a),time_):0;
    Vec prev=a.pos;a.pos=combat_move(combat_space(a),a.pos,d*(speed(a)*step_seconds*bp/10000.));
    a.velocity=(a.pos-prev)*(1/step_seconds);
    if(distance(a.velocity,{})>.01){
        // Keep the current sprite axis on near-diagonals while sidestepping.
        double bias=a.id==1?1.:(a.direction%2?.8:1.25);
        a.direction=std::abs(a.velocity.x)>std::abs(a.velocity.y)*bias?(a.velocity.x>0?1:3):(a.velocity.y>0?0:2);
    }
}
void World::follow(Actor&a){
    if(a.cursor>=a.way.size()){a.velocity={};return;}
    if(a.id!=1&&!combat_space(a)){
        move(a,traffic_.steer(terrain_,a,speed(a)*step_seconds));
        return;
    }
    Vec delta=a.way[a.cursor]-a.pos;double len=distance(delta,{});
    if(len<.12){++a.cursor;if(a.cursor>=a.way.size()){a.velocity={};return;}delta=a.way[a.cursor]-a.pos;len=distance(delta,{});}
    move(a,delta*(1/std::max(len,speed(a)*step_seconds)));
}
int World::near_site(Vec p,double radius)const{
    int best=-1;double d=radius;
    for(size_t i=0;i<terrain_.landmarks().size();++i){auto&s=terrain_.landmarks()[i];double r=distance(p,local(s.x,s.y));if(r<d){best=int(i);d=r;}}
    return best;
}
void World::grant_xp(Actor&a,int xp){
    auto result=combat::add_experience(a.level,a.xp,xp);if(!result.valid)return;
    const auto before=stats(a);a.level=result.level;a.xp=result.xp;
    const auto after=stats(a);
    if(a.hp>0)a.hp=std::min(after.hp,a.hp+after.hp-before.hp);
    a.energy=std::min(after.energy,a.energy+after.energy-before.energy);
}
void World::interact(Actor&a,int i){
    if(a.hp<=0||i<0||i>=int(terrain_.landmarks().size())||time_<a.next_action)return;
    const auto&s=terrain_.landmarks()[i];
    if(distance(a.pos,local(s.x,s.y))>1.7)return;
    a.next_action=time_+20;
    auto st=stats(a);
    if(s.kind==SiteKind::town||s.kind==SiteKind::inn){
        if(a.energy<st.energy||a.hp<st.hp){a.energy=std::min(st.energy,a.energy+18);a.hp=std::min(st.hp,a.hp+12);a.intent=Intent::recover;++a.actions;}
    }else{
        resource_harvest(a,i);
    }
}
void World::think(Actor&a){
    auto st=stats(a);
    const auto traits=combat::ai::personality(seed_,a.id);
    const int sell_at=combat::ai::sell_threshold(traits);
    const int energy_at=std::max(8,st.energy*combat::ai::recover_energy_percent(traits)/100);
    if(work_shift(a)){if(a.id==4)market_merchant(a);return;}
    if(market_visit(a,sell_at))return;
    const bool town=a.energy<energy_at||a.hp*100<st.hp*combat::ai::retreat_hp_percent(traits);
    if(visit_room(a))return;
    if(a.target<0&&leisure_walk(a,town))return;
    if(a.target>=0 && a.cursor<a.way.size()){
        if(a.energy>st.energy*.70 && distance(a.pos,a.way.back())>60)technique(a);
        follow(a);a.intent=Intent::travel;return;}
    a.velocity={};
    if(a.target>=0){
        interact(a,a.target);
        auto kind=terrain_.landmarks()[a.target].kind;
        bool town=kind==SiteKind::town||kind==SiteKind::inn;
        bool done=town?(a.energy>=st.energy&&a.hp>=st.hp):(material_count(a)>=sell_at||a.energy<energy_at||!resource_possible(a,a.target));
        if(!done && distance(a.pos,local(terrain_.landmarks()[a.target].x,terrain_.landmarks()[a.target].y))<1.7)return;
        a.target=-1;a.next_plan=time_+3+a.id%8;
    }
    if(time_<a.next_plan)return;
    int best=-1;double score=1e9;
    for(size_t i=0;i<terrain_.landmarks().size();++i){
        auto&s=terrain_.landmarks()[i];bool is_town=s.kind==SiteKind::town||s.kind==SiteKind::inn;
        if(town!=is_town||(!is_town&&!resource_possible(a,int(i))))continue;
        double d=distance(a.pos,local(s.x,s.y));
        if(!is_town){
            // Estimate competition, never reserve or debit stock en route.
            // Allow one more unit per three seconds of walking (node regen).
            int supply=resource_stock(int(i))+int(d/(speed(a)*3.));
            int demand=traffic_.incoming(int(i))*std::max(1,sell_at-material_count(a));
            if(demand>=supply)continue;
        }
        d+=combat::ai::peaceful_site_bias(traits,is_town,s.kind==SiteKind::quarry,s.kind==SiteKind::cavern,d);
        d+=double(mix(seed_+a.id*73+uint32_t(time_/80+i*47))%1000)/100.;
        if(d<score){score=d;best=int(i);}
    }
    if(best<0){
        a.next_plan=time_+15+mix(seed_+a.id+uint32_t(time_))%25;
        a.intent=Intent::idle;
        return;
    }
    auto&s=terrain_.landmarks()[best];Vec center=local(s.x,s.y);
    auto stop=site_approach(terrain_,center,mix(seed_+a.id*73+best*151));
    a.way=terrain_.path(a.pos,stop);a.cursor=0;
    if(a.way.empty())a.way=terrain_.path(a.pos,center);
    if(a.way.empty()){a.next_plan=time_+20;return;}
    a.target=best;a.intent=Intent::travel;
}
void World::tick(const MarketWalletResolver& inactive_wallet){
    struct Reset { const MarketWalletResolver*& ptr;~Reset(){ptr=nullptr;} } reset{tick_wallets_};
    tick_wallets_=&inactive_wallet;
    ++time_;if(time_%10==0)market_.expire(time_);arena_.prepare(*this);encounter_.prepare(*this);Actor&p=people_[0];
    if(p.hp>0&&(combat_space(p)!=0||!ledger_.advance_rest(p,time_))){if(distance(command_.direction,{})>0)move(p,command_.direction);else follow(p);}
    if(command_.interact&&p.hp>0&&combat_space(p)==0)interact(p,near_site(p.pos,1.7));
    command_.interact=false;
    encounter_.resolve(*this);arena_.after_battle(*this);
}
}
