#include "../native/core/world.hpp"
#include <algorithm>
#include <cassert>
#include <iostream>
using namespace mmo;

namespace {
Actor walker(uint32_t id,Vec start,std::vector<Vec> route){
    Actor a;a.id=id;a.pos=start;a.way=std::move(route);
    assert(!a.way.empty());
    return a;
}
void advance(const Terrain&t,const FootTraffic& traffic,Actor&a){
    constexpr double stride=.46;
    Vec old=a.pos;
    Vec command=traffic.steer(t,a,stride);
    assert(distance(command,{})<=1.000001);
    a.pos=t.move(a.pos,command*stride);
    a.velocity=(a.pos-old)*(1./World::step_seconds);
    assert(t.clear(a.pos)&&distance(old,a.pos)<=stride+.000001);
    // The pending segment must also be loadable mid-step.
    if(a.cursor<a.way.size()){
        Vec d=a.way[a.cursor]-a.pos;
        int n=int(distance(d,{})*10)+1;
        for(int i=1;i<=n;++i)assert(t.clear(a.pos+d*(double(i)/n)));
    }
}
}
int main(){
    Terrain terrain(true);
    FootTraffic traffic;
    Vec center=local(30,75);
    // A pursuit replan first points back to an old grid anchor.
    auto turn=walker(11,center, {center+Vec{-2,0},center+Vec{0,3},center+Vec{4,3}});
    advance(terrain,traffic,turn);
    assert(turn.velocity.x>0&&turn.velocity.y>0);

    Vec left=center-Vec{6,0},right=center+Vec{6,0};
    auto east=walker(12,left,{right}),west=walker(13,right,{left});
    double separation=12;
    for(int tick=0;tick<45;++tick){
        traffic.clear();traffic.add(east);traffic.add(west);
        advance(terrain,traffic,east);advance(terrain,traffic,west);
        assert(east.velocity.x>=0&&west.velocity.x<=0);
        separation=std::min(separation,distance(east.pos,west.pos));
    }
    assert(separation>.52&&distance(east.pos,right)<.03&&distance(west.pos,left)<.03);
    std::vector<Vec> stops;
    for(unsigned key=0;key<18;++key){
        auto p=site_approach(terrain,center,key);
        assert(terrain.clear(p)&&distance(p,center)<1.7);
        for(Vec used:stops)assert(distance(p,used)>.52);
        stops.push_back(p);
    }
    // Pass a stationary traveller on the approach, then physically enter
    // and leave each building. Never allow a shortcut through solid walls.
    for(const auto&r:terrain.interiors()){
        Vec outside{r.door_x+.5,r.door_y+1.5},inside{r.stop_x+.5,r.stop_y+.5};
        auto waiting=walker(1,outside,{outside});
        traffic.clear();traffic.add(waiting);
        auto a=walker(17,outside,terrain.path(outside,inside));
        for(auto goal:{inside,outside}){
            int crossings=0;
            for(int i=0;i<500&&a.cursor<a.way.size();++i){
                Vec before=a.pos;
                advance(terrain,traffic,a);
                if(r.contains(before.x,before.y)!=r.contains(a.pos.x,a.pos.y)){
                    ++crossings;
                    assert(a.pos.x>=r.door_x-1&&a.pos.x<r.door_x+1);
                }
            }
            assert(crossings==1&&distance(a.pos,goal)<.03);
            if(goal.y==inside.y)a=walker(17,a.pos,terrain.path(a.pos,outside));
        }
    }
    std::cout<<"Head-on clearance "<<separation<<", 18 distinct stops, "
             <<terrain.interiors().size()<<" door round trips passed\n";
}
