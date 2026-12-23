#include "../native/facilities/authoring.hpp"
#include <cassert>
#include <set>
#include <vector>
#include <queue>
#include <iostream>
using namespace mmo;
int main(){
    Interior room{6,Facility::guild_office,851,781,26,20,864,800,0,0,{},{}};
    facilities::Plan p{room};facilities::guild_office(p);
    auto id=[&](int x,int y){return(y-room.y)*room.w+x-room.x;};
    std::vector<bool> blocked(room.w*room.h);
    for(int y=0;y<room.h;y++)for(int x=0;x<room.w;x++)
        if(x==0||x==room.w-1||y==0||y==room.h-1)
            blocked[y*room.w+x]=!(y==room.h-1&&(x==12||x==13));
    for(auto prop:room.furnishing)for(int y=prop.y;y<prop.y+prop.h;y++)for(int x=prop.x;x<prop.x+prop.w;x++){
        int i=id(x,y);assert(i>=0&&i<int(blocked.size())&&!blocked[i]);blocked[i]=true;
    }
    std::vector<bool> reached(blocked.size());std::queue<int> q;
    int door=id(room.door_x,room.door_y);q.push(door);reached[door]=true;
    constexpr int dx[]={1,-1,0,0},dy[]={0,0,1,-1};
    while(!q.empty()){
        int v=q.front();q.pop();
        for(int d=0;d<4;d++){
            int x=v%room.w+dx[d],y=v/room.w+dy[d];if(x<0||x>=room.w||y<0||y>=room.h)continue;
            int k=y*room.w+x;if(blocked[k]||reached[k])continue;
            reached[k]=true;q.push(k);
        }
    }
    std::set<std::pair<int,int>> unique;
    for(auto [x,y]:room.seats){assert(unique.emplace(x,y).second);assert(reached[id(x,y)]);}
    assert(room.seats.size()==30&&reached[id(room.stop_x,room.stop_y)]);
    std::cout<<"GUILD OFFICE: "<<room.w*room.h<<" footprint, "<<room.furnishing.size()
             <<" solid furnishings, all "<<room.seats.size()<<" unique wait points and registry stop reachable from double threshold.\n";
}
