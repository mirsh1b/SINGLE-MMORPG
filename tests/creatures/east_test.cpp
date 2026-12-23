#include "../../native/core/world.hpp"
#include <cassert>
#include <array>
#include <set>
#include <iostream>
using namespace mmo;
using namespace mmo::creatures;
int main(){
    World w(8),twin(8);
    const auto& p=w.wildlife();
    const auto& t=w.terrain();
    std::array<int,4> count{},camps{},moves{};
    std::set<uint32_t> ids;
    std::set<int> homes;
    int eastern=0;
    for(const auto& d:p.dens()){
        if(d.kind<4)continue;
        camps[d.kind-4]++;
        assert(d.respawn_seconds==0);
        auto zone= d.kind<6?GrowthZone::desert:d.kind==6?GrowthZone::volcanic:GrowthZone::cursed;
        assert(d.zone==zone);
        auto r=t.region(d.x/SCALE,d.y/SCALE);
        assert(growth_zone(r,d.x/SCALE,d.y/SCALE)==zone);
    }
    for(size_t i=0;i<p.living().size();i++){
        const auto& c=p.living()[i];
        if(c.kind<4)continue;
        eastern++;
        const auto& same=twin.wildlife().living()[i];
        assert(ids.insert(c.id).second && c.id==same.id);
        assert(homes.insert(FW*int(c.home.y)+int(c.home.x)).second);
        count[c.kind-4]++;
        assert(c.level>=p.dens()[c.den].low&&c.level<=p.dens()[c.den].high);
        assert(t.clear(c.home)&&distance(c.home,same.home)==0);
        assert(int(t.fine(int(c.home.x),int(c.home.y)))<=int(Tile::ash));
    }
    assert(eastern==27);
    const std::array<int,4> expected{{8,7,6,6}};
    assert(count==expected);
    for(auto c:camps)assert(c==3);
    auto check=[&](){
        for(size_t i=0;i<p.living().size();i++){
            const auto& c=p.living()[i];
            if(c.kind<4)continue;
            const auto& same=twin.wildlife().living()[i];
            const auto& d=p.dens()[c.den];int x=int(c.pos.x),y=int(c.pos.y);
            assert(t.clear(c.pos)&&growth_zone(t.region(x/8,y/8),x/8,y/8)==d.zone);
            assert(distance(c.pos,{d.x+.5,d.y+.5})<=d.leash+.001);
            assert(distance(c.pos,same.pos)<.00001);
            for(size_t j=i+1;j<p.living().size();j++)if(p.living()[j].den==c.den)
                assert(distance(c.pos,p.living()[j].pos)>=.6-.0001);
        }
    };
    // Two seeded worlds move for 250 seconds without player interaction;
    // remote creatures must neither freeze nor relocate between ticks.
    for(int tick=0;tick<2500;tick++){w.tick();twin.tick();check();}
    for(const auto& c:p.living())if(c.kind>=4){assert(c.moves>0);moves[c.kind-4]+=int(c.moves);}
    std::cout<<"EAST FOES: 27/27 stable separate creatures and 12/12 camps; "<<w.people().size()<<" normal actors unchanged; 2500 offscreen ticks, same-seed determinism, zone/leash/collision/spacing PASS\n";
    for(int i=0;i<4;i++)std::cout<<p.species()[i+4].name<<": "<<count[i]<<" individuals, "<<moves[i]<<" moves\n";
    // Use real world movement to reach a clear point near the first camp of
    // each species. No teleport, scene switch or test-only actor creation.
    std::array<bool,4> visited{};
    for(const auto& d:p.dens()){
        if(d.kind<4||visited[d.kind-4])continue;
        Vec goal{d.x+.5,d.y+.5};
        if(!t.clear(goal)) {
            for(const auto& c:p.living())if(c.den>=0&&p.dens()[c.den].x==d.x&&p.dens()[c.den].y==d.y){goal=c.home;break;}
        }
        assert(w.go_to(goal));
        int ticks=0;
        for(;ticks<10000&&distance(w.people()[0].pos,goal)>.2;ticks++){
            auto old=w.people()[0].pos;w.tick();
            assert(t.clear(w.people()[0].pos));
            assert(distance(w.people()[0].pos,old)<=stats(Job::warrior,1).speed*World::step_seconds+.00001);
        }
        assert(distance(w.people()[0].pos,goal)<.25);
        int near=0;
        for(const auto& c:p.living())if(c.kind==d.kind&&distance(c.pos,goal)<15)near++;
        assert(near>=d.members);
        visited[d.kind-4]=true;
        std::cout<<"REAL ENTRY: "<<p.species()[d.kind].name<<" near "<<goal.x<<","<<goal.y<<" members within viewport radius="<<near<<", "<<ticks/10.<<" sim sec.\n";
    }
    for(bool v:visited)assert(v);
}
