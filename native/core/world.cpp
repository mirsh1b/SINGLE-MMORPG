#include "world.hpp"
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
    }return {};
}
World::World(int npcs,uint32_t seed):wildlife_(terrain_,seed),seed_(seed){
    npcs=std::clamp(npcs,0,1999);people_.reserve(npcs+1);
    for(int i=0;i<=npcs;++i){
        Actor a;a.id=i+1;a.job=Job(i%3);
        // The small slice starts near the bridge; benchmark agents span the continent.
        const auto& home=sites()[mix(seed+i)%sites().size()];
        constexpr Vec starts[]={{-2,3},{-8,3},{8,4},{-3,-1},{6,-3},{-11,-2},{5,7},{-5,6},{10,1}};
        Vec p=i<=8?local(105,96)+starts[i]:local(home.x,home.y);
        if(i<=8){
            const auto wants=p;bool found=false;
            for(int r=0;r<=7&&!found;r++)for(int dy=-r;dy<=r&&!found;dy++)
                for(int dx=-r;dx<=r&&!found;dx++){
                    if(std::max(std::abs(dx),std::abs(dy))!=r)continue;
                    Vec candidate=wants+Vec{double(dx),double(dy)};
                    if(!terrain_.clear(candidate))continue;
                    bool spaced=true;for(const auto&o:people_)if(distance(candidate,o.pos)<1.9)spaced=false;
                    if(spaced){p=candidate;found=true;}
                }
        }
        if(!terrain_.clear(p))p=local(105,96);
        a.pos=p;auto s=stats(a.job,a.level);a.hp=s.hp;a.energy=s.energy;
        a.next_plan=uint64_t(i%37);people_.push_back(std::move(a));
    }
    start_services();
}
void World::select(Job j){
    Actor&a=people_[0];a.job=j;auto s=stats(j,a.level);a.hp=s.hp;a.energy=s.energy;
}
bool World::go_to(Vec p){
    auto&a=people_[0];
    if(!terrain_.clear(p))return false;
    auto path=terrain_.path(a.pos,p);if(path.empty())return false;
    ledger_.stop_rest(a);a.way=std::move(path);a.cursor=0;command_.direction={};return true;
}
bool World::technique(Actor&a){
    // Everyone operates under this identical stamina/cooldown contract.
    constexpr int duration[]={20,32,25};constexpr int cost[]={8,7,10};
    int j=int(a.job);if(time_<a.ready_at||a.energy<cost[j])return false;
    a.energy-=cost[j];a.swift_until=time_+duration[j];a.ready_at=time_+150;return true;
}
double World::speed(const Actor&a)const{
    constexpr double bonus[]={1.75,1.42,1.60};
    return stats(a.job,a.level).speed*(time_<a.swift_until?bonus[int(a.job)]:1.);
}
void World::move(Actor&a,Vec d){
    const double length=distance(d,{});if(length>1)d=d*(1/length);
    Vec prev=a.pos;a.pos=terrain_.move(a.pos,d*(speed(a)*step_seconds));
    a.velocity=(a.pos-prev)*(1/step_seconds);
    if(distance(a.velocity,{})>.01)a.direction=std::abs(a.velocity.x)>std::abs(a.velocity.y)?(a.velocity.x>0?1:3):(a.velocity.y>0?0:2);
}
void World::follow(Actor&a){
    if(a.cursor>=a.way.size()){a.velocity={};return;}
    Vec delta=a.way[a.cursor]-a.pos;double len=distance(delta,{});
    if(len<.12){++a.cursor;if(a.cursor>=a.way.size()){a.velocity={};return;}delta=a.way[a.cursor]-a.pos;len=distance(delta,{});}
    move(a,delta*(1/std::max(len,speed(a)*step_seconds)));
}
int World::near_site(Vec p,double radius)const{
    int best=-1;double d=radius;
    for(size_t i=0;i<sites().size();++i){auto&s=sites()[i];double r=distance(p,local(s.x,s.y));if(r<d){best=int(i);d=r;}}
    return best;
}
void World::grant_xp(Actor&a,int xp){
    a.xp+=xp;
    while(a.xp>=a.level*60){a.xp-=a.level*60;++a.level;auto s=stats(a.job,a.level);a.hp=s.hp;a.energy=s.energy;}
}
void World::interact(Actor&a,int i){
    if(i<0||i>=int(sites().size())||time_<a.next_action)return;
    const auto&s=sites()[i];
    if(distance(a.pos,local(s.x,s.y))>1.7)return;
    a.next_action=time_+20;
    auto st=stats(a.job,a.level);
    if(s.kind==SiteKind::town||s.kind==SiteKind::inn){
        if(a.goods){a.gold+=a.goods*int(price());a.goods=0;a.intent=Intent::sell;++a.actions;}
        else if(a.energy<st.energy||a.hp<st.hp){a.energy=std::min(st.energy,a.energy+18);a.hp=std::min(st.hp,a.hp+12);a.intent=Intent::recover;++a.actions;}
    }else{
        const int cost=s.kind==SiteKind::cavern?12:7;
        if(a.energy<cost||a.goods>=12)return;
        a.energy-=cost;++a.goods;++a.actions;
        if(s.kind==SiteKind::cavern){a.hp=std::max(1,a.hp-2);a.intent=Intent::train;grant_xp(a,9);}
        else{a.intent=Intent::gather;grant_xp(a,5);}
    }
}
void World::think(Actor&a){
    auto st=stats(a.job,a.level);
    if(work_shift(a))return;
    if(visit_room(a))return;
    if(a.target>=0 && a.cursor<a.way.size()){
        if(a.energy>st.energy*.70 && distance(a.pos,a.way.back())>60)technique(a);
        follow(a);a.intent=Intent::travel;return;}
    a.velocity={};
    if(a.target>=0){
        interact(a,a.target);
        auto kind=sites()[a.target].kind;
        bool town=kind==SiteKind::town||kind==SiteKind::inn;
        bool done=town?(a.goods==0&&a.energy>=st.energy&&a.hp>=st.hp):(a.goods>=5||a.energy<15);
        if(!done && distance(a.pos,local(sites()[a.target].x,sites()[a.target].y))<1.7)return;
        a.target=-1;a.next_plan=time_+3+a.id%8;
    }
    if(time_<a.next_plan)return;
    const bool town=a.goods>=5||a.energy<15||a.hp<st.hp/2;
    int best=-1;double score=1e9;
    for(size_t i=0;i<sites().size();++i){
        auto&s=sites()[i];bool is_town=s.kind==SiteKind::town||s.kind==SiteKind::inn;
        if(town!=is_town)continue;
        double d=distance(a.pos,local(s.x,s.y));
        d+=double(mix(seed_+a.id*73+uint32_t(time_/80+i*47))%1000)/100.;
        if(d<score){score=d;best=int(i);}
    }
    if(best<0)return;
    auto&s=sites()[best];a.way=terrain_.path(a.pos,local(s.x,s.y));a.cursor=0;
    if(a.way.empty()){a.next_plan=time_+20;return;}
    a.target=best;a.intent=Intent::travel;
}
void World::tick(){
    ++time_;wildlife_.step(terrain_,time_);Actor&p=people_[0];
    if(!ledger_.advance_rest(p,time_)){if(distance(command_.direction,{})>0)move(p,command_.direction);else follow(p);}
    if(command_.interact)interact(p,near_site(p.pos,1.7));
    command_.interact=false;
    for(size_t i=1;i<people_.size();++i)think(people_[i]);
}
}
