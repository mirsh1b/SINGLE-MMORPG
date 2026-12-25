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
        auto p=position(v.fighter);auto key=std::make_tuple(v.fighter.space,cell(p.x),cell(p.y));
        buckets_[key].push_back(&v);
        if(v.fighter.ref.kind==Kind::creature){
            creatures_.push_back(&v);
            if(v.den>=0)dens_[{v.fighter.space,v.den}].push_back(&v);
        }
        if(v.state.cast.active&&v.state.cast.ability)casts_[key].push_back(&v);
    }
}
const Unit* SenseIndex::find(Ref r)const{auto i=ids_.find(r);return i==ids_.end()?nullptr:i->second;}
const std::vector<const Unit*>& SenseIndex::den_members(uint32_t space,int den)const{
    static const std::vector<const Unit*> empty;
    auto i=dens_.find({space,den});return i==dens_.end()?empty:i->second;
}
std::vector<const Unit*> SenseIndex::nearby(uint32_t space,Point p,int r)const{return nearby_in(buckets_,space,p,r);}
std::vector<const Unit*> SenseIndex::nearby_casts(uint32_t space,Point p,int r)const{return nearby_in(casts_,space,p,r);}
std::vector<const Unit*> SenseIndex::nearby_in(const Buckets& buckets,uint32_t space,Point p,int r)const{
    std::vector<const Unit*> result;if(r<0)return result;
    for(int y=cell(p.y-r);y<=cell(p.y+r);y++)for(int x=cell(p.x-r);x<=cell(p.x+r);x++){
        auto i=buckets.find({space,x,y});if(i==buckets.end())continue;
        for(auto* u:i->second)if(distance(p,position(u->fighter))<=r)result.push_back(u);
    }
    std::sort(result.begin(),result.end(),[&](auto*a,auto*b){
        auto aa=distance(p,position(a->fighter)),bb=distance(p,position(b->fighter));
        return aa==bb?a->fighter.ref<b->fighter.ref:aa<bb;
    });
    return result;
}
std::pair<unsigned,unsigned> SenseIndex::crowd_around(const Unit&target,const Unit&observer)const{
    // All decisions read the same start-of-tick units. Each creature's
    // surrounding crowd is counted once, not repeatedly sorted for every NPC.
    constexpr int radius=450;
    auto center=position(target.fighter);
    auto it=mob_crowd_.find(target.fighter.ref);
    if(it==mob_crowd_.end()){
        Crowd result;
        for(int y=cell(center.y-radius);y<=cell(center.y+radius);y++)
            for(int x=cell(center.x-radius);x<=cell(center.x+radius);x++){
                auto bucket=buckets_.find({target.fighter.space,x,y});if(bucket==buckets_.end())continue;
                for(auto*u:bucket->second){
                    if(u->fighter.ref.kind==Kind::creature||!detail::alive(*u)||distance(center,position(u->fighter))>radius)continue;
                    ++result.total;if(u->fighter.party)++result.party[u->fighter.party];
                }
            }
        it=mob_crowd_.emplace(target.fighter.ref,std::move(result)).first;
    }
    unsigned total=it->second.total,allies=0;
    if(observer.fighter.party){auto p=it->second.party.find(observer.fighter.party);if(p!=it->second.party.end())allies=p->second;}
    if(observer.fighter.ref.kind!=Kind::creature&&observer.fighter.space==target.fighter.space&&
       detail::alive(observer)&&distance(center,position(observer.fighter))<=radius&&total){
        --total;if(observer.fighter.party&&allies)--allies;
    }
    return {total-allies,allies};
}
}
