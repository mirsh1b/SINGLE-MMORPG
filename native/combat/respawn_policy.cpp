#include "respawn_policy.hpp"
#include <algorithm>
#include <cstdlib>
#include <set>
namespace mmo::combat::ai {
unsigned active_grinders(const std::vector<GrinderSample>& samples,int den,Point center,int radius,
                         int low,int high){
    if(den<0||radius<1||radius>6400||low<1||high<low||high>100)return 0;
    std::set<std::pair<Kind,uint32_t>> present;
    const int64_t radius2=int64_t(radius)*radius;
    for(auto&s:samples){
        if(!s.ref||s.space||!s.alive||!s.engaged||s.target_den!=den||
           (s.ref.kind!=Kind::npc&&s.ref.kind!=Kind::player)||
           s.level<std::max(1,low-4)||s.level>std::min(100,high+7))continue;
        int64_t dx=int64_t(s.pos.x)-center.x,dy=int64_t(s.pos.y)-center.y;
        if(std::abs(dx)>radius||std::abs(dy)>radius||dx*dx+dy*dy>radius2)continue;
        // Count stable identity exactly once, even duplicate snapshots of
        // the same actor or a life generation transition in the input.
        present.emplace(s.ref.kind,s.ref.id);
    }
    return unsigned(present.size());
}
unsigned adaptive_respawn_ticks(unsigned base,unsigned grinders){
    if(base==0||grinders<=1)return base;
    // At most the pressure of 32 true grinders; first additions help most,
    // smoothly asymptotic toward 3x speed. Never instant or zero ticks.
    const unsigned extra=std::min(grinders,32u)-1;
    const unsigned speed_bp=10000+20000*extra/(extra+6);
    const unsigned timed=unsigned((uint64_t(base)*10000+speed_bp-1)/speed_bp);
    const unsigned floor=std::max(std::min(base,100u),unsigned((uint64_t(base)+2)/3));
    return std::min(base,std::max(floor,timed));
}
}
