#include "../native/core/world.hpp"
#include <cassert>
#include <chrono>
#include <iostream>
using namespace mmo;
int main(){
    Terrain t;
    for(size_t a=0;a<sites().size();++a){
        auto&s=sites()[a];
        auto p=t.path({131.5,96.5},{s.x+.5,s.y+.5});
        assert(!p.empty());
        for(auto v:p)assert(t.clear(v));
    }
    World a(8),b(8);
    assert(a.people().size()==9);a.select(Job::ranger);b.select(Job::ranger);
    a.command({{1,1},false});a.tick();assert(distance(a.people()[0].velocity,{})<=4.60001);
    a.command({});b.tick();
    for(int n=0;n<2000;++n){a.tick();b.tick();}
    int advanced=0;
    for(size_t i=1;i<a.people().size();++i){
        const auto&x=a.people()[i];const auto&y=b.people()[i];
        assert(x.id==i+1&&t.clear(x.pos)&&x.pos.x==y.pos.x&&x.pos.y==y.pos.y&&x.gold==y.gold&&x.xp==y.xp);
        assert(x.actions>0);advanced+=x.level>1;
    }
    assert(advanced>0);
    World path(0);assert(path.go_to({181.5,96.5}));
    for(int i=0;i<300;++i)path.tick();
    assert(distance(path.people()[0].pos,{181.5,96.5})<.2);
    // Shared interaction: human uses the same harvest and XP rules as AI.
    World p(0);assert(p.go_to({87.5,111.5}));for(int i=0;i<250;++i)p.tick();
    p.command({{},true});p.tick();assert(p.people()[0].goods==1&&p.people()[0].xp==5);
    std::cout<<"World sites: "<<sites().size()<<"; autonomous NPCs: "<<a.people().size()-1<<"; leveled: "<<advanced<<"\n";
    World large(1999);
    auto start=std::chrono::steady_clock::now();
    for(int n=0;n<300;++n)large.tick();
    auto ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
    int activity=0;for(size_t i=1;i<large.people().size();++i)activity+=large.people()[i].actions>0;
    assert(large.people().size()==2000&&activity>0);
    std::cout<<"Benchmark: 1 player + 1999 NPCs, 300 ticks, "<<ms<<" ms, "<<activity<<" NPCs performed resource actions\n";
}
