#include "../../native/combat/spatial.hpp"
#include "../../native/core/sight.hpp"
#include <cassert>
#include <cmath>
#include <iostream>

using namespace mmo;
using namespace mmo::combat;
using namespace mmo::combat::spatial;

namespace {
struct TerrainRules final:Rules {
    const Terrain& terrain;
    explicit TerrainRules(const Terrain& t):terrain(t){}
    const AbilityDef* ability(SkillId)const override{return nullptr;}
    bool permission(const FighterView& a,const FighterView& b,bool help)const override{
        // Exercise the real world LOS only; faction/city permission is
        // independently tested by the authoritative WorldRules/resolver gate.
        return !help&&a.space==0&&b.space==0&&a.ref!=b.ref;
    }
    bool los(const FighterView& a,const FighterView& b)const override{
        return a.space==0&&b.space==0&&line_of_sight(terrain,
            {a.x_centi/100.,a.y_centi/100.},{b.x_centi/100.,b.y_centi/100.});
    }
};
FighterView unit(Kind k,uint32_t id,Vec pos,int& hp,int& mp){
    FighterView f;f.ref={k,id,1};f.hp=&hp;f.resource=&mp;
    f.x_centi=int32_t(std::lround(pos.x*100));f.y_centi=int32_t(std::lround(pos.y*100));return f;
}
}
int main(){
    Terrain terrain;TerrainRules rules(terrain);
    const Pattern p{Shape::circle,TargetMode::enemy_area,0,300,0,8};
    size_t accepted=0,blocked=0;
    for(const auto& r:terrain.interiors()){
        for(int i=1;i<r.w-1;++i){
            Vec out{r.x+i+.5,r.door_y+1.5},in=out+Vec{0,-2.};
            if(sight_blocker(terrain.fine(int(out.x),int(out.y)))||
               sight_blocker(terrain.fine(int(in.x),int(in.y))))continue;
            const bool pass=(int(out.x)==r.door_x||int(out.x)==r.door_x-1);
            // Both attack directions have the exact same physical result.
            for(int direction=0;direction<2;++direction){
                auto a=direction?in:out,b=direction?out:in;
                int hp1=100,hp2=100,mp1=100,mp2=100;
                auto source=unit(Kind::npc,1,a,hp1,mp1),target=unit(Kind::creature,2,b,hp2,mp2);
                auto l=lock(p,source,source,1,5,rules);assert(l&&contains(l.telegraph,at(target)));
                auto res=resolve(l.telegraph,source,{&target},5,rules);
                assert(res&&res.targets.size()==(pass?1u:0u));
                if(pass)assert(res.targets.front()==target.ref);
                (pass?accepted:blocked)++;
            }
        }
    }
    assert(accepted>=28&&blocked>=200);
    std::cout<<"Spatial overworld LOS: "<<accepted<<" real open-door hits, "<<blocked<<" real solid-wall rejections.\n";
}
