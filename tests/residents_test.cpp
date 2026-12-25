#include "../native/characters/residents.hpp"
#include <cassert>
#include <iostream>
#include <set>
#include <map>
using namespace mmo;
using namespace characters;
int main(){
    std::set<std::string_view> names;std::set<uint64_t> keys;std::set<uint16_t> ordinal;
    std::set<std::pair<int,int>> spots;std::map<int,int> villages,roles;
    std::set<std::array<unsigned,7>> profiles;
    std::set<std::array<unsigned,3>> schedules;
    int fast=0,slow=0,fastImpatient=0,slowPersistent=0;
    int masters=0,impatient=0,grinders=0;
    for(const auto&r:residents()){
        auto s=play_skills(r.id);
        auto plan=leveling_routine(r.id);
        assert(plan.period_ticks>0&&plan.offset_ticks<plan.period_ticks&&plan.pace<=100);
        assert(schedules.insert({plan.pace,plan.period_ticks,plan.offset_ticks}).second);
        int pauses=0;
        for(int t=0;t<plan.period_ticks;++t){
            pauses+=plan.on_break(t);
            assert(plan.on_break(t)==plan.on_break(t+plan.period_ticks));
        }
        assert(pauses==plan.break_ticks()&&pauses>0&&pauses<plan.period_ticks);
        fast+=plan.pace>=90;slow+=plan.pace<=10;
        fastImpatient+=plan.pace>=90&&s.persistence<=20;
        slowPersistent+=plan.pace<=10&&s.persistence>=80;
        std::array<unsigned,7> values{s.reaction,s.positioning,s.rotation,s.resources,s.tactics,s.teamwork,s.persistence};
        assert(profiles.insert(values).second);
        unsigned weakest=100;
        for(int i=0;i<6;i++){assert(values[i]<=100);weakest=std::min(weakest,values[i]);}
        assert(s.persistence<=100);
        masters+=weakest>=90&&s.persistence>=90;
        impatient+=weakest>=80&&s.persistence<20;
        grinders+=weakest<50&&s.persistence>=90;
        assert(resident(r.id)==&r&&resident_name(r.id)==r.name);
        assert(names.insert(r.name).second&&keys.insert(r.traits.key).second&&ordinal.insert(r.login_ordinal).second);
        assert(spots.emplace(r.birth_x,r.birth_y).second);
        assert(r.job==((r.id>100&&r.id%6==1)?3:(r.id-1)%3)&&r.login_ordinal==r.id-1);
        assert(r.village==0||(r.village>=1601&&r.village<=1606));
        auto old=combat::ai::personality(52,r.id);
        assert(r.traits.key==old.key&&r.traits.version==old.version&&r.traits.bravery==old.bravery&&
          r.traits.greed==old.greed&&r.traits.caution==old.caution&&r.traits.sociability==old.sociability&&
          r.traits.farming==old.farming&&r.traits.trade==old.trade&&r.traits.exploring==old.exploring&&r.traits.tavern==old.tavern);
        assert(r.ambition>=12&&r.ambition<=88&&r.thrift>=12&&r.thrift<=88&&r.trust>=12&&r.trust<=88&&
               r.pvp>=12&&r.pvp<=88&&r.craft>=12&&r.craft<=88);
        villages[r.village]++;roles[r.job]++;
    }
    assert(schedules.size()==1999&&fast>0&&slow>0&&fastImpatient>0&&slowPersistent>0);
    std::cout<<"Distinct schedules "<<schedules.size()<<", fast "<<fast<<", slow "<<slow<<'\n';
    assert(profiles.size()==1999&&masters>0&&masters<20&&impatient>0&&grinders>0);
    std::cout<<"Distinct skill profiles: "<<profiles.size()<<", all 90+: "<<masters<<", skilled but impatient: "<<impatient<<'\n';
    assert(names.size()==1999&&keys.size()==1999&&spots.size()==1999&&villages[0]==8);
    assert(roles[3]==317);
    assert(!resident(0)&&!resident(1)&&!resident(2001)&&resident_name(1)=="Герой");
    for(auto&[id,n]:villages)std::cout<<"Village "<<id<<"="<<n<<'\n';
    std::cout<<"PASS 1999 fixed authored unique identities, names, trait keys, physical spawns and login ordinals; canonical identities and traits preserved, fourth-class roster authored\n";
}
