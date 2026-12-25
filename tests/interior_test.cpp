#include "../native/core/world.hpp"
#include <cassert>
#include <cmath>
#include <iostream>
#include <algorithm>
#include <set>
using namespace mmo;
bool close(Vec p, Vec q){return distance(p,q)<.23;}
int main(){
    World w(8);const auto& t=w.terrain();
    assert(!t.interiors().empty());
    const auto it=std::find_if(t.interiors().begin(),t.interiors().end(),[](const auto& i){return i.type==Facility::tavern;});
    assert(it!=t.interiors().end());const auto& r=*it;
    assert(r.type==Facility::tavern && r.w>=24 && r.h>=18 && r.seats.size()>=30);
    Vec stop{r.stop_x+.5,r.stop_y+.5};
    Vec sill{r.door_x+.5,r.door_y+.5};
    Vec outside{r.door_x+.5,r.door_y+1.5};
    assert(t.clear(stop)&&t.clear(sill)&&t.clear(outside));
    // All four solid walls except the actual door; furniture occupies matching cells.
    for(int j=0;j<r.h;j++)for(int i=0;i<r.w;i++)if(i==0||j==0||i==r.w-1||j==r.h-1){
        bool door=(r.x+i==r.door_x||r.x+i==r.door_x-1)&&r.y+j==r.door_y;
        assert(t.clear({r.x+i+.5,r.y+j+.5})==door);
    }
    for(const auto& prop:r.furnishing)for(int j=0;j<prop.h;j++)for(int i=0;i<prop.w;i++)
        assert(!t.clear({prop.x+i+.5,prop.y+j+.5}));
    // The local path and the continent path both use the same physical doorway.
    assert(!t.path(local(181,96),stop).empty());
    assert(!t.path(stop,local(181,96)).empty());
    // Direct wall approach from the room never crosses it.
    Vec wall_test{r.x+1.5,r.y+5.5};
    assert(t.clear(wall_test)&&t.move(wall_test,{-4,0}).x>=r.x+1.25);
    for(Vec target:{outside,stop,outside}){
        assert(w.go_to(target));bool passed_door=false;
        for(int i=0;i<600&&!close(w.people()[0].pos,target);i++){
            Vec a=w.people()[0].pos;w.tick();Vec b=w.people()[0].pos;
            assert(distance(a,b)<=stats(Job::warrior,1).speed*World::step_seconds+.00001);
            assert(t.clear(b));
            if(r.contains(a.x,a.y)!=r.contains(b.x,b.y)){
                assert(b.x>=sill.x-1.5&&b.x<=sill.x+.5 && std::abs(b.y-(r.door_y+1))<.5);
                passed_door=true;
            }
        }
        assert(close(w.people()[0].pos,target));
        if(target.y==stop.y)assert(passed_door);
        if(target.y==outside.y&&!r.contains(w.people()[0].pos.x,w.people()[0].pos.y))assert(t.clear(target));
    }
    // Real keyboard-equivalent directional movement through the open threshold.
    w.command({{0,-1},false});
    for(int i=0;i<8;i++)w.tick();
    assert(r.contains(w.people()[0].pos.x,w.people()[0].pos.y));
    w.command({{0,1},false});
    for(int i=0;i<9;i++)w.tick();
    assert(!r.contains(w.people()[0].pos.x,w.people()[0].pos.y));
    w.command({});
    // NPC decisions and movement run without any player viewport or scene.
    World social(8);assert(social.go_to(local(181,96)));
    bool entered[9]{},exited[9]{};int transitions=0;
    for(int ticks=0;ticks<5000;ticks++){
        auto previous=social.people();social.tick();
        for(size_t i=1;i<previous.size();i++){
            Vec a=previous[i].pos,b=social.people()[i].pos;
            bool old=r.contains(a.x,a.y),now=r.contains(b.x,b.y);
            // A real match has its own geometry outside the continent.
            assert(social.combat_clear(social.combat_space(social.people()[i]),b));
            if(old==now)continue;
            assert(b.x>=sill.x-1.5&&b.x<=sill.x+.5&&std::abs(b.y-(r.door_y+1))<.8);
            transitions++;
            if(now)entered[i]=true;
            else if(entered[i])exited[i]=true;
        }
    }
    int visitors=0;for(int i=1;i<=8;i++)visitors+=exited[i];
    assert(visitors>0&&transitions>=visitors*2);
    assert(close(social.people()[0].pos,local(181,96)));
    // Thirty simultaneous load-test visitors, not thirty newly spawned NPCs
    // in the actual game. Distinct seats use the same path and movement grid.
    struct Visit {Vec pos,seat;std::vector<Vec> path;size_t cursor=0;};
    std::vector<Visit> group;std::set<std::pair<int,int>> unique;
    for(auto [x,y]:r.seats){
        assert(unique.emplace(x,y).second);Vec seat{x+.5,y+.5};assert(t.clear(seat));
        Vec start{};
        for(int yy=r.door_y+3;yy<r.door_y+10;yy++)for(int xx=r.x;xx<r.x+r.w;xx++){
            Vec at{xx+.5,yy+.5};if(!t.clear(at))continue;
            bool used=false;for(auto& visitor:group)if(distance(at,visitor.pos)<.5)used=true;
            if(used||t.path(at,seat).empty())continue;
            start=at;break;
        }
        assert(t.clear(start)&&start.x>0);
        auto route=t.path(start,seat);assert(!route.empty()&&!t.path(seat,start).empty());
        group.push_back({start,seat,std::move(route)});
    }
    for(int tick=0;tick<2000;tick++)for(auto& visitor:group){
        if(visitor.cursor>=visitor.path.size())continue;
        Vec d=visitor.path[visitor.cursor]-visitor.pos;double len=distance(d,{});
        if(len<.08){visitor.cursor++;continue;}
        double step=stats(Job::warrior,1).speed*World::step_seconds;
        visitor.pos=t.move(visitor.pos,d*(std::min(step,len)/len));
        assert(t.clear(visitor.pos));
    }
    for(const auto& visitor:group)assert(close(visitor.pos,visitor.seat));
    for(size_t a=0;a<group.size();a++)for(size_t b=a+1;b<group.size();b++)
        assert(distance(group[a].pos,group[b].pos)>.9);
    std::cout<<"LOAD: "<<group.size()<<" independently routed simultaneous walkers reached distinct seats.\n";
    std::cout<<"INTERIOR: one native tavern ("<<r.w<<"x"<<r.h<<"), "<<r.furnishing.size()
        <<" solid furnishings, threshold via route+steering, wall blocked, bidirectional continent path, "
        <<visitors<<" autonomous visitors completed entry/exit, "<<transitions<<" native crossings.\n";
}
