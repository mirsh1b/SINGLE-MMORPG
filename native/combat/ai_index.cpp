#include "ai_internal.hpp"
#include <limits>
namespace mmo::combat::ai {
namespace {
constexpr int grid=800;
int cell(int32_t n){return n>=0?n/grid:(n-grid+1)/grid;}
}
Point position(const FighterView& v){return {v.x_centi,v.y_centi};}
double distance(Point a,Point b){return std::hypot(double(a.x)-b.x,double(a.y)-b.y);}
SenseIndex::SenseIndex(const std::vector<Unit>& u):units_(u){
    for(const auto& v:u){
        if(!v.fighter.ref)continue;
        ids_.emplace(v.fighter.ref,&v);
        auto p=position(v.fighter);buckets_[{v.fighter.space,cell(p.x),cell(p.y)}].push_back(&v);
    }
}
const Unit* SenseIndex::find(Ref r)const{auto i=ids_.find(r);return i==ids_.end()?nullptr:i->second;}
std::vector<const Unit*> SenseIndex::nearby(uint32_t space,Point p,int r)const{
    std::vector<const Unit*> result;if(r<0)return result;
    for(int y=cell(p.y-r);y<=cell(p.y+r);y++)for(int x=cell(p.x-r);x<=cell(p.x+r);x++){
        auto i=buckets_.find({space,x,y});if(i==buckets_.end())continue;
        for(auto* u:i->second)if(distance(p,position(u->fighter))<=r)result.push_back(u);
    }
    std::sort(result.begin(),result.end(),[&](auto*a,auto*b){
        auto aa=distance(p,position(a->fighter)),bb=distance(p,position(b->fighter));
        return aa==bb?a->fighter.ref<b->fighter.ref:aa<bb;
    });
    return result;
}
}
