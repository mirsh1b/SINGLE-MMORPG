#include "../../native/combat/personality.hpp"
#include <tuple>
#include <set>
#include <cassert>
#include <iostream>
using namespace mmo::combat::ai;
int main(){
    std::set<uint64_t> ids;
    std::set<std::tuple<int,int,int,int,int,int,int,int>> traits;
    int cautious=0,bold=0,visit=0,farm=0;
    for(uint32_t id=2;id<=101;id++){
        auto a=personality(52,id),b=personality(52,id);
        assert(a.key==b.key&&a.bravery==b.bravery&&a.tavern==b.tavern);
        assert(ids.insert(a.key).second);
        assert(traits.emplace(a.bravery,a.greed,a.caution,a.sociability,a.farming,a.trade,a.exploring,a.tavern).second);
        cautious+=retreat_hp_percent(a)>=40;bold+=maximum_level_gap(a)>=3;
        visit+=prefers_tavern(a,100,65,4);farm+=prefers_farm(a,100,100,100);
        assert(!prefers_farm(a,100,1,1));
    }
    assert(cautious>0&&bold>0&&visit>0&&visit<100&&farm>0&&farm<100);
    Personality shy{},daring{};shy.caution=88;shy.bravery=12;daring.caution=12;daring.bravery=88;
    assert(retreat_hp_percent(shy)>retreat_hp_percent(daring));
    assert(maximum_level_gap(shy)<maximum_level_gap(daring));
    int a=0,b=0;shy.key=daring.key=123;shy.sociability=shy.tavern=12;daring.sociability=daring.tavern=88;
    for(uint64_t i=0;i<2000;i+=20){a+=prefers_tavern(shy,i,75,7);b+=prefers_tavern(daring,i,75,7);}
    assert(b>a);
    std::cout<<"PERSONALITY PASS: 100 unique persistent profiles; same seed/ID repeats. Choices differ: cautious="
             <<cautious<<" bold="<<bold<<" visits="<<visit<<" farm="<<farm<<"; shy/social tavern "<<a<<"/"<<b<<"\n";
}
