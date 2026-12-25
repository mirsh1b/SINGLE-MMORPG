#include "../../native/core/world.hpp"
#include <algorithm>
#include <cassert>
#include <iostream>
#include <unordered_map>

// Optional production-size regression run, independent of render distance.
// python tools/native_tests.py tests/combat/traffic_world.cpp
using namespace mmo;
int main(){
    constexpr int population=1999,ticks=500;
    World world(population,52,true);
    assert(world.use_profile(0,Job::warrior));
    std::vector<Vec> last(population+2);
    int moving=0,reversals=0,stops=0,overlaps=0,peak_gatherers=0;
    for(int tick=0;tick<ticks;++tick){
        world.tick();
        std::unordered_map<int,std::vector<Vec>> cells;
        std::vector<int> visits(world.terrain().landmarks().size());
        for(const auto&a:world.people()){
            if(a.id==1)continue;
            if(a.hp<=0||world.combat_space(a)){last[a.id]={};continue;}
            assert(world.terrain().clear(a.pos));
            if(a.target>=0){
                auto kind=world.terrain().landmarks()[a.target].kind;
                if(kind!=SiteKind::town&&kind!=SiteKind::inn)
                    peak_gatherers=std::max(peak_gatherers,++visits[a.target]);
            }
            int cell=int(a.pos.y)*FW+int(a.pos.x);
            for(int y=-1;y<=1;++y)for(int x=-1;x<=1;++x){
                auto it=cells.find(cell+y*FW+x);
                if(it!=cells.end())for(Vec p:it->second)overlaps+=distance(p,a.pos)<.52;
            }
            cells[cell].push_back(a.pos);
            Vec u=last[a.id],v=a.velocity;last[a.id]=v;
            double before=distance(u,{}),now=distance(v,{});
            if(now<.05){stops+=before>.05;continue;}
            ++moving;
            if(before>.05&&u.x*v.x+u.y*v.y<-.8*before*now)++reversals;
        }
    }
    std::cout<<"NPC moving ticks "<<moving<<", stops "<<stops<<", reversals "<<reversals
             <<", overlapping pair-ticks "<<overlaps<<", peak incoming at one resource "
             <<peak_gatherers<<std::endl;
    // Guard against eliminating traffic simply by leaving the world idle.
    assert(moving>population*ticks/2);
    assert(peak_gatherers>0&&peak_gatherers<population/4);
    assert(reversals<moving/100&&overlaps<moving/4);
}
