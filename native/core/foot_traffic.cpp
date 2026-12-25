#include "foot_traffic.hpp"
#include "world.hpp"
#include <algorithm>
#include <cmath>

namespace mmo {
namespace {
double dot(Vec a,Vec b){return a.x*b.x+a.y*b.y;}
int bucket(Vec p){return int(p.y/3)*FW+int(p.x/3);}

// Cover the entire swept footprint, including the x-then-y substeps of
// Terrain::move. Only used for shortcuts. A tight passage keeps its A* path.
bool corridor(const Terrain& t,Vec from,Vec to){
    Vec d=to-from;
    int n=std::max(1,int(std::ceil(std::max(std::abs(d.x),std::abs(d.y))*2)));
    Vec step=d*(1./n);
    constexpr double padding=.26+.09;
    double rx=padding+std::abs(step.x)*.5,ry=padding+std::abs(step.y)*.5;
    for(int i=0;i<n;++i){
        Vec mid=from+step*(i+.5);
        for(int y=int(std::floor(mid.y-ry));y<=int(std::floor(mid.y+ry));++y)
            for(int x=int(std::floor(mid.x-rx));x<=int(std::floor(mid.x+rx));++x)
                if(!t.walkable(x,y))return false;
    }
    return true;
}

void look_ahead(const Terrain&t,Actor&a){
    auto& way=a.way;
    while(a.cursor<way.size()&&distance(a.pos,way[a.cursor])<.025)++a.cursor;
    if(a.cursor+1>=way.size()||distance(a.pos,way[a.cursor])>8)return;
    // Look past the sector centre even when a fresh pursuit path starts
    // behind us. Keep the untouched suffix, including the exact destination.
    size_t end=a.cursor+1;
    while(end+1<way.size()&&end<a.cursor+10&&distance(a.pos,way[end])<10)++end;
    for(size_t i=end;i>a.cursor;--i){
        Vec corner=way[i-1],leg=way[i]-corner;
        double len=distance(leg,{});
        if(distance(a.pos,way[i])<=12&&corridor(t,a.pos,way[i])){
            a.cursor=i;
            return;
        }
        if(len<=2||distance(a.pos,corner)>10)continue;
        Vec exit=corner+leg*(std::min(5.,len*.5)/len);
        if(corridor(t,a.pos,exit)){
            a.cursor=i-1;
            way[a.cursor]=exit;
            return;
        }
    }
}
}

void FootTraffic::clear(){heads_.clear();walkers_.clear();destinations_.clear();}
void FootTraffic::add(const Actor&a){
    if(a.target>=0)++destinations_[a.target];
    int& head=heads_[bucket(a.pos)];
    walkers_.push_back({a.id,a.pos,a.velocity,head});
    head=int(walkers_.size());
}
int FootTraffic::incoming(int site)const{
    auto it=destinations_.find(site);
    return it==destinations_.end()?0:it->second;
}

double FootTraffic::avoidance(const Actor&a,Vec forward)const{
    const Vec right{-forward.y,forward.x};
    int key=bucket(a.pos);
    double side=0;
    for(int y=-1;y<=1;++y)for(int x=-1;x<=1;++x){
        auto it=heads_.find(key+y*FW+x);
        if(it==heads_.end())continue;
        for(int i=it->second;i;i=walkers_[i-1].next){
            const auto& other=walkers_[i-1];
            if(other.id==a.id)continue;
            Vec gap=other.pos-a.pos;
            double ahead=dot(gap,forward);
            if(ahead<-.25||ahead>2.6)continue;
            double closing=dot(a.velocity-other.velocity,forward);
            double horizon=std::clamp(.95+closing*.18,.8,2.6);
            if(ahead>=horizon)continue;
            double across=dot(gap,right);
            if(std::abs(across)>=1.)continue;
            // Meet head-on by keeping right. When travelling together,
            // break exact ties by stable identity so a pair can separate.
            double sign=across>0?-1.:1.;
            if(std::abs(across)<.06)
                sign=dot(other.velocity,forward)<0||a.id<other.id?1.:-1.;
            side+=sign*(1.-std::abs(across))*(1.-std::max(0.,ahead)/horizon);
        }
    }
    return std::clamp(side*1.35,-.78,.78);
}

Vec FootTraffic::steer(const Terrain&t,Actor&a,double stride)const{
    look_ahead(t,a);
    if(a.cursor==a.way.size())return {};
    Vec goal=a.way[a.cursor],delta=goal-a.pos;
    double len=distance(delta,{});
    if(len<=stride)return delta*(1./stride);
    Vec forward=delta*(1./len),right{-forward.y,forward.x};
    double side=avoidance(a,forward);
    // Carry some of the previous heading through bends, but never continue
    // away from a new objective or orbit the final chair/counter.
    double speed=distance(a.velocity,{});
    if(speed>.1&&dot(a.velocity,forward)>0)
        side=.64*side+.36*dot(a.velocity,right)/speed;
    side*=std::min(1.,(len-stride)/1.2);
    if(std::abs(side)<.015)return forward;
    Vec dir=forward+right*side;
    dir=dir*(1./distance(dir,{}));
    Vec next=a.pos+dir*stride;
    // A lateral step must leave a valid route from the new position. Bound
    // the test on long roads by preserving a point on the original segment.
    Vec join=len>10?a.pos+forward*7:goal;
    if(!corridor(t,a.pos,next)||!corridor(t,next,join))return forward;
    if(len>10){
        if(a.cursor>0)a.way[--a.cursor]=join;
        else a.way.insert(a.way.begin(),join);
    }
    return dir;
}

Vec site_approach(const Terrain&t,Vec center,uint32_t key){
    // Two staggered rings inside the same 1.7-cell interaction radius.
    for(unsigned i=0;i<18;++i){
        unsigned slot=(key%18+i)%18;
        double angle=slot<12?slot*.5235987755982988:(slot-12+.25)*1.0471975511965976;
        double radius=slot<12?1.42:.72;
        Vec stop=center+Vec{std::cos(angle),std::sin(angle)}*radius;
        if(corridor(t,center,stop))return stop;
    }
    return center;
}
}
