#include "../../native/combat/respawn_policy.hpp"
#include <cassert>
#include <iostream>
using namespace mmo::combat;
using namespace mmo::combat::ai;
int main(){
    std::vector<GrinderSample> s={
        {{Kind::player,1,1},0,{1000,1000},3,true,true,7},
        {{Kind::npc,2,1},0,{1100,1000},3,true,true,7},
        {{Kind::npc,2,2},0,{1100,1000},3,true,true,7}, // duplicate identity
        {{Kind::npc,3,1},0,{1000,1200},3,false,true,7},
        {{Kind::npc,4,1},0,{1000,1200},3,true,false,7},
        {{Kind::npc,5,1},1,{1000,1200},3,true,true,7},
        {{Kind::creature,6,1},0,{1000,1000},3,true,true,7},
        {{Kind::npc,7,1},0,{1000,1000},99,true,true,7},
        {{Kind::npc,8,1},0,{1000,1000},3,true,true,8},
        {{Kind::npc,9,1},0,{5000,1000},3,true,true,7}
    };
    assert(active_grinders(s,7,{1000,1000},1800,1,5)==2);
    for(unsigned base:{0u,1u,40u,100u,250u,300u,450u,1200u,UINT32_MAX}){
        unsigned prior=base;for(unsigned n=0;n<=2000;++n){
            auto a=adaptive_respawn_ticks(base,n);
            assert(a<=prior&&a<=base&&a>=std::min(base,100u)&&uint64_t(a)*3>=base);
            prior=a;
        }
        assert(adaptive_respawn_ticks(base,0)==base&&adaptive_respawn_ticks(base,1)==base);
        assert(adaptive_respawn_ticks(base,32)==adaptive_respawn_ticks(base,2000));
    }
    std::cout<<"300 base ticks, actual grinders: ";for(unsigned n:{0u,1u,2u,4u,8u,16u,32u,2000u})
        std::cout<<n<<":"<<adaptive_respawn_ticks(300,n)<<" ";
    std::cout<<"\nPASS actual same-den alive eligible unique identities only, monotonic diminishing acceleration, min 10s/floor and cap <=3x\n";
}
