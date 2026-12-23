#include "../native/core/world.hpp"
#include <cassert>
#include <iostream>
#include <set>
#include <sstream>
using namespace mmo;
static std::vector<std::string> records(const std::string&s,const std::string& k){std::istringstream in(s);std::vector<std::string> out;for(std::string l;std::getline(in,l);)if(l.rfind(k,0)==0)out.push_back(l);return out;}
int main(){
    World old(8),world(World::active_population),same(World::active_population),other(World::active_population,53);
    assert(world.people().size()==101&&world.wildlife().living().size()==57);
    std::set<std::pair<int,int>> starts;std::set<int> homes,classes;size_t changed=0;
    for(size_t i=0;i<101;i++){
        const auto&a=world.people()[i];assert(a.id==i+1&&world.terrain().clear(a.pos));
        assert(a.level==1&&a.xp==0&&a.actions==0);
        assert(starts.emplace(int(a.pos.x),int(a.pos.y)).second);
        assert(a.job==same.people()[i].job&&distance(a.pos,same.people()[i].pos)==0);
        if(i<9)assert(distance(a.pos,old.people()[i].pos)==0);
        else{auto&home=sites()[mix(52+i)%sites().size()];homes.insert(int(&home-&sites().front()));changed+=distance(a.pos,other.people()[i].pos)>.1;}
        if(i)classes.insert(int(a.job));
    }
    assert(homes.size()>=12&&classes.size()==3&&changed>75);
    for(int k=0;k<2000;k++)old.tick();
    auto legacy=old.shared_checkpoint(),ledger=old.service_checkpoint();assert(!world.restore_shared(legacy));
    assert(world.restore_shared(legacy,true)&&world.restore_services(ledger));
    auto now=records(world.shared_checkpoint(),"NPC "),prev=records(legacy,"NPC ");
    assert(std::equal(prev.begin(),prev.end(),now.begin()));
    assert(records(world.shared_checkpoint(),"FOE ")==records(legacy,"FOE "));
    assert(world.tick_count()==old.tick_count()&&world.ledger().account(2).bank==old.ledger().account(2).bank);
    for(int i=9;i<=100;i++){const auto&a=world.people()[i];assert(a.xp==0&&a.level==1&&a.actions==0);}
    const auto first=world.people();int movers=0,remote=0,actions=0;
    for(int k=0;k<4000;k++)world.tick();
    for(int i=1;i<=100;i++){auto&a=world.people()[i];if(distance(first[i].pos,a.pos)>1)movers++;
        if(i>8&&distance(a.pos,world.player().pos)>75&&a.actions>0)remote++;
        if(a.actions>0)actions++;
        if(i>8&&a.xp>0)assert(a.actions>0);}
    assert(movers>=90&&remote>=70&&actions>=80);
    auto expanded=world.shared_checkpoint();assert(same.restore_shared(expanded)&&same.shared_checkpoint()==expanded);
    std::cout<<"100 autonomous + 1 player / 57 separate creatures; "<<homes.size()<<" homes; "<<movers<<" moved; "<<remote<<" distant newly added NPCs performed real actions; 8 saved NPCs and all creatures preserved exactly.\n";
}
