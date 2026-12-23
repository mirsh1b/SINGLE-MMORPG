#include "terrain.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <queue>
#include <vector>

namespace mmo {
std::vector<Vec> Terrain::path(Vec from,Vec to)const{
    int sx=int(from.x),sy=int(from.y),tx=int(to.x),ty=int(to.y);
    if(!walkable(sx,sy)||!walkable(tx,ty))return {};
    int start=sy*W+sx,end=ty*W+tx;
    std::vector<int> cost(W*H,1000000000),parent(W*H,-1);
    using Q=std::pair<int,int>;
    std::priority_queue<Q,std::vector<Q>,std::greater<Q>> open;
    auto h=[&](int i){return (std::abs(i%W-tx)+std::abs(i/W-ty))*10;};
    cost[start]=0;open.push({h(start),start});
    constexpr int dx[]={1,-1,0,0},dy[]={0,0,1,-1};
    while(!open.empty()){
        auto [priority,i]=open.top();open.pop();
        if(priority!=cost[i]+h(i))continue;
        if(i==end)break;
        for(int d=0;d<4;++d){
            int x=i%W+dx[d],y=i/W+dy[d];if(!walkable(x,y))continue;
            int j=y*W+x,v=cost[i]+(tile(x,y)==Tile::road||tile(x,y)==Tile::bridge?10:12);
            if(v<cost[j]){cost[j]=v;parent[j]=i;open.push({v+h(j),j});}
        }
    }
    if(start!=end&&parent[end]<0)return {};
    std::vector<Vec> result;
    for(int i=end;i!=start;i=parent[i])result.push_back({i%W+.5,i/W+.5});
    std::reverse(result.begin(),result.end());
    if(result.empty())result.push_back({tx+.5,ty+.5});
    return result;
}
}
