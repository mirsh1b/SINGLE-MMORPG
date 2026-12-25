#include "../native/combat/classes.hpp"
#include "../native/core/world.hpp"
#include <cassert>
#include <cmath>
#include <chrono>
#include <iostream>
using namespace mmo;
int main(){
    Terrain t;
    for(size_t a=0;a<sites().size();++a){
        auto&s=sites()[a];
        auto p=t.path(local(105,96),local(s.x,s.y));
        assert(!p.empty());
        Vec before=local(105,96);
        for(auto v:p){for(int k=0;k<=int(distance(before,v)*2);k++){
            Vec at=before+(v-before)*(k/std::max(1.,std::ceil(distance(before,v)*2)));assert(t.clear(at));
        }assert(t.clear(v));before=v;}
    }
    assert(FW==2304&&FH==1536&&t.buildings().size()>150);
    for(auto u:t.buildings()){
        // Ground flowers/reeds are deliberately passable, unlike boulders or buildings.
        const bool soft=u.style==36||u.style==41||u.style==42||u.style==43||
                        u.style==50||u.style==53||u.style==54;
        for(int dy=0;dy<u.h;dy++)for(int dx=0;dx<u.w;dx++)
            assert(t.walkable(u.x+dx,u.y+dy)==soft);
    }
    World a(8),b(8);
    assert(a.people().size()==9);a.select(Job::ranger);b.select(Job::ranger);
    a.command({{1,1},false});a.tick();assert(distance(a.people()[0].velocity,{})<=4.60001);
    a.command({});b.tick();
    for(int n=0;n<16000;++n){a.tick();b.tick();}
    int advanced=0;
    for(size_t i=1;i<a.people().size();++i){
        const auto&x=a.people()[i];const auto&y=b.people()[i];
        assert(x.id==i+1&&t.clear(x.pos)&&x.pos.x==y.pos.x&&x.pos.y==y.pos.y&&x.gold==y.gold&&x.xp==y.xp);
        if(x.id==2||x.id==3){assert(a.staff_present(x.id==2?1001:1003));}
        else assert(x.actions>0);
        advanced+=x.level>1;
    }
    assert(advanced>0);
    for(int j=0;j<3;j++){World skill(0);skill.select(Job(j));auto old=skill.people()[0].energy;
        assert(skill.player_technique()&&!skill.player_technique()&&skill.people()[0].energy<old);
        assert(skill.speed(skill.people()[0])>stats(Job(j),1).speed);
        for(int k=0;k<151;k++)skill.tick();
        assert(skill.speed(skill.people()[0])==stats(Job(j),1).speed&&skill.player_technique());
    }
    World path(0);assert(path.go_to(local(181,96)));
    for(int i=0;i<2200;++i)path.tick();
    assert(distance(path.people()[0].pos,local(181,96))<.2);
    {auto route=t.path(local(105,96),local(181,96));double len=0;Vec last=local(105,96);
     for(auto q:route){len+=distance(q,last);last=q;}
     double duration=len/stats(Job::warrior,1).speed;assert(duration>=120&&duration<=180);
     std::cout<<"Lipovets -> Rubezh: "<<len<<" walking cells, "<<duration<<" s as warrior\n";}
    // Shared interaction: human uses the same harvest and XP rules as AI.
    World p(0);assert(p.use_profile(0,Job::warrior));
    Vec quarry=local(119,63); // Starter ore. The forest grove requires a higher level.
    assert(p.go_to(quarry));
    for(int i=0;i<1800&&distance(p.player().pos,quarry)>.2;++i)p.tick();
    assert(distance(p.player().pos,quarry)<.2);
    int before_xp=p.player().xp;
    p.command({{},true});p.tick();
    assert(p.material_count(p.player())==1&&p.player().xp-before_xp==combat::xp_for_harvest(1,1,1));
    std::cout<<"World sites: "<<sites().size()<<"; autonomous NPCs: "<<a.people().size()-1<<"; leveled: "<<advanced<<"\n";
    World large(1999);
    auto start=std::chrono::steady_clock::now();
    for(int n=0;n<300;++n)large.tick();
    auto ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
    int activity=0;for(size_t i=1;i<large.people().size();++i)activity+=large.people()[i].actions>0;
    assert(large.people().size()==2000&&activity>0);
    std::cout<<"Benchmark: 1 player + 1999 NPCs, 300 ticks, "<<ms<<" ms, "<<activity<<" NPCs performed resource actions\n";
}
