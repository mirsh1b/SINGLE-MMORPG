#include "terrain.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <queue>

namespace mmo {
namespace {
constexpr int DX[]={1,-1,0,0},DY[]={0,0,1,-1};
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
    if(std::abs(dx)+std::abs(dy)!=1)return false;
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
    std::vector<int> cost(W*H,1000000000),parent(W*H,-1);
    using Q=std::pair<int,int>;std::priority_queue<Q,std::vector<Q>,std::greater<Q>> open;
    auto h=[&](int i){return (std::abs(i%W-tx)+std::abs(i/W-ty))*10;};
    cost[start]=0;open.push({h(start),start});
    while(!open.empty()){
        auto [priority,i]=open.top();open.pop();
        if(priority!=cost[i]+h(i))continue;
        if(i==end)break;
        for(int d=0;d<4;++d){
            int x=i%W+DX[d],y=i/W+DY[d];
            if(x<0||y<0||x>=W||y>=H||!passage(i%W,i/W,x,y))continue;
            int j=y*W+x,v=cost[i]+(tile(x,y)==Tile::road||tile(x,y)==Tile::bridge?10:12);
            if(v<cost[j]){cost[j]=v;parent[j]=i;open.push({v+h(j),j});}
        }
    }
    if(start!=end&&parent[end]<0)return {};
    std::vector<Vec> back,result;
    for(int i=end;i!=start;i=parent[i])back.push_back(local(i%W,i/W));
    for(auto p:head)append(result,p);
    for(auto i=back.rbegin();i!=back.rend();i++)append(result,*i);
    for(auto p:tail)append(result,p);
    return result;
}
}
