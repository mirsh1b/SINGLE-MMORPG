#include "terrain.hpp"
#include "macro_nav.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <queue>

namespace mmo {
namespace {
constexpr int DX[]={1,-1,0,0},DY[]={0,0,1,-1};
constexpr int inf_cost=1000000000;
struct Scratch {
    std::array<int,W*H> cost{},parent{};
    std::array<uint32_t,W*H> stamp{};
    uint32_t epoch=0;
    void begin(){if(++epoch==0){stamp.fill(0);epoch=1;}}
    int get(int i)const{return stamp[i]==epoch?cost[i]:inf_cost;}
    void mark(int i,int c,int p){stamp[i]=epoch;cost[i]=c;parent[i]=p;}
};
thread_local Scratch scratch;
void append(std::vector<Vec>& result,Vec p){
    if(!result.empty()&&distance(result.back(),p)<1.e-6)return;
    if(result.size()>=2){
        Vec a=result[result.size()-2],b=result.back(),u=b-a,v=p-b;
        if(std::abs(u.x*v.y-u.y*v.x)<1.e-6){
            // A sector gateway may be beyond the selected doorway. A
            // collinear retrace can be removed without inventing walkable
            // space, since the replacement segment was already traversed.
            if(distance(a,p)<1.e-6)result.pop_back();else result.back()=p;
            return;
        }
    }
    result.push_back(p);
}
}
bool Terrain::passage(int ax,int ay,int bx,int by)const{
    const int dx=bx-ax,dy=by-ay;
    if(std::abs(dx)+std::abs(dy)!=1||ax<0||ay<0||bx<0||by<0||ax>=W||ay>=H||bx>=W||by>=H)return false;
    if(nav_){
        int d=dx==1?0:dx==-1?1:dy==1?2:3;
        return (nav_->exits[ay*W+ax]&(1<<d))!=0;
    }
    int x=ax*SCALE+SCALE/2,y=ay*SCALE+SCALE/2;
    for(int k=0;k<=SCALE;k++,x+=dx,y+=dy)if(!walkable(x,y))return false;
    return true;
}
std::vector<Vec> Terrain::approach(Vec from,Vec to)const{
    constexpr int N=SCALE*4;
    int ox=std::min(int(from.x),int(to.x))-SCALE,oy=std::min(int(from.y),int(to.y))-SCALE;
    auto idx=[&](Vec p){return (int(p.y)-oy)*N+int(p.x)-ox;};
    if(std::abs(from.x-to.x)>=N/2||std::abs(from.y-to.y)>=N/2)return {};
    int first=idx(from),end=idx(to);
    if(!clear(from)||!clear(to))return {};
    std::array<int,N*N> prev{},q{};prev.fill(-1);int h=0,t=0;
    prev[first]=first;q[t++]=first;
    while(h<t&&prev[end]<0){
        int a=q[h++];for(int d=0;d<4;d++){
            int x=a%N+DX[d],y=a/N+DY[d];if(x<0||y<0||x>=N||y>=N)continue;
            int k=y*N+x;if(prev[k]>=0||!walkable(ox+x,oy+y))continue;
            prev[k]=a;q[t++]=k;
        }
    }
    if(prev[end]<0)return {};
    std::vector<Vec> result;
    for(int i=end;;i=prev[i]){
        result.push_back({ox+i%N+.5,oy+i/N+.5});if(i==first)break;
    }
    std::reverse(result.begin(),result.end());
    if(distance(result.back(),to)>.01)result.push_back(to);
    return result;
}
std::vector<Vec> Terrain::path(Vec from,Vec to)const{
    if(!clear(from)||!clear(to))return {};
    const Interior* a=nullptr;const Interior* b=nullptr;
    for(const auto& room:interiors_){
        if(room.contains(from.x,from.y))a=&room;
        if(room.contains(to.x,to.y))b=&room;
    }
    if(a&&a==b)return room_path(from,to,*a);
    Vec start=from,end=to;
    std::vector<Vec> before,after,combined;
    if(a){start={a->door_x+.5,a->door_y+1.5};before=room_path(from,start,*a);if(before.empty())return {};}
    if(b){end={b->door_x+.5,b->door_y+1.5};after=room_path(end,to,*b);if(after.empty())return {};}
    auto middle=macro_path(start,end);if(middle.empty())return {};
    for(auto p:before)append(combined,p);
    for(auto p:middle)append(combined,p);
    for(auto p:after)append(combined,p);
    return combined;
}
std::vector<Vec> Terrain::anchored_path(Vec from,Vec to)const{
    if(!clear(from)||!clear(to))return {};
    if(std::abs(from.x-to.x)<SCALE*2&&std::abs(from.y-to.y)<SCALE*2&&distance(from,to)<SCALE*3)
        if(auto near=approach(from,to);!near.empty())return near;
    int sx=int(from.x)/SCALE,sy=int(from.y)/SCALE,tx=int(to.x)/SCALE,ty=int(to.y)/SCALE;
    auto head=approach(from,local(sx,sy)),tail=approach(local(tx,ty),to);
    if(head.empty()||tail.empty())return {};
    int start=sy*W+sx,end=ty*W+tx;
    if(nav_&&nav_->component[start]!=nav_->component[end])return {};
    std::vector<uint32_t> back;
    const uint64_t key=(uint64_t(uint32_t(start))<<32)|uint32_t(end);
    if(start!=end&&(!nav_||!nav_->lookup(key,back))){
        // Preserve the original A* neighbor order, priority and tie-breaking.
        // Reuse scratch for this thread only; no gameplay state in the cache.
        scratch.begin();
        using Q=std::pair<int,int>;
        std::priority_queue<Q,std::vector<Q>,std::greater<Q>> open;
        auto h=[&](int i){return (std::abs(i%W-tx)+std::abs(i/W-ty))*10;};
        scratch.mark(start,0,-1);open.push({h(start),start});
        while(!open.empty()){
            auto [priority,i]=open.top();open.pop();
            if(priority!=scratch.get(i)+h(i))continue;
            if(i==end)break;
            for(int d=0;d<4;++d){
                int x=i%W+DX[d],y=i/W+DY[d];
                if(x<0||y<0||x>=W||y>=H||!passage(i%W,i/W,x,y))continue;
                int j=y*W+x,v=scratch.get(i)+(tile(x,y)==Tile::road||tile(x,y)==Tile::bridge?10:12);
                if(v<scratch.get(j)){scratch.mark(j,v,i);open.push({v+h(j),j});}
            }
        }
        if(scratch.get(end)==inf_cost)return {};
        for(int i=end;i!=start;i=scratch.parent[i])back.push_back(uint32_t(i));
        if(nav_)nav_->remember(key,back);
    }
    std::vector<Vec> result;
    for(auto p:head)append(result,p);
    for(auto i=back.rbegin();i!=back.rend();i++)append(result,local(int(*i%W),int(*i/W)));
    for(auto p:tail)append(result,p);
    return result;
}
}
