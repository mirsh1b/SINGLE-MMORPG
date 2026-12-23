#include "../native/core/world.hpp"
#include <iostream>
#include <set>
#include <cassert>
using namespace mmo;
int main(){
    World w(8),twin(8);const auto& pop=w.wildlife();const auto& t=w.terrain();
    std::set<uint32_t> ids;std::set<int> homes;
    std::cerr<<"camps="<<pop.dens().size()<<" creatures="<<pop.living().size()<<" playerlike="<<w.people().size()<<'\n';
    for(auto d:pop.dens())std::cerr<<d.kind<<" ("<<d.x<<","<<d.y<<") "<<d.members<<'\n';
    assert(pop.dens().size()==24&&pop.living().size()==57&&w.people().size()==9);
    for(auto& s:pop.species())assert(!s.key.empty()&&!s.name.empty());
    for(size_t i=0;i<pop.living().size();i++){
        auto c=pop.living()[i],other=twin.wildlife().living()[i];auto d=pop.dens()[c.den];
        assert(c.id==other.id&&distance(c.home,other.home)==0&&ids.insert(c.id).second);
        assert(homes.insert(FW*int(c.home.y)+int(c.home.x)).second);
        assert(c.level>=d.low&&c.level<=d.high&&t.clear(c.home)&&d.respawn_seconds==0);
    }
    for(int k=0;k<2000;++k){w.tick();for(const auto& c:pop.living()){
        auto d=pop.dens()[c.den];assert(t.clear(c.pos)&&distance(c.pos,{d.x+.5,d.y+.5})<=d.leash+.001);
    }}
    for(const auto& c:pop.living())assert(c.moves>0);
    std::cout<<"CREATURE PASS: stable IDs, 57 autonomous roamers in 24 camps, 8 species, separate from 9 playerlike; 2000 off-camera ticks\n";
}
