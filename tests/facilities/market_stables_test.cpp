#include "../../native/facilities/authoring.hpp"
#include <cassert>
#include <array>
#include <iostream>
#include <queue>
#include <set>
#include <cmath>

using namespace mmo;
using namespace mmo::facilities;

void check(Facility type,int h,void(*author)(Plan&),int expected){
    Interior r{};r.type=type;r.w=26;r.h=h;r.x=100;r.y=200;
    r.door_x=r.x+13;r.door_y=r.y+h-1;
    Plan p{r};author(p);
    bool blocked[20][26]{};
    for(int y=0;y<h;y++)for(int x=0;x<26;x++){
        blocked[y][x]=x==0||x==25||y==0||(y==h-1&&x!=12&&x!=13);
    }
    const std::array<std::pair<int,int>,6> footprint{{{6,2},{2,2},{2,2},{1,2},{1,1},{4,1}}};
    for(auto prop:r.furnishing){
        assert(footprint[static_cast<int>(prop.kind)]==std::make_pair(prop.w,prop.h));
        for(int y=prop.y-r.y;y<prop.y-r.y+prop.h;y++)
            for(int x=prop.x-r.x;x<prop.x-r.x+prop.w;x++){
                assert(x>=0&&x<26&&y>=0&&y<h&&!blocked[y][x]);
                blocked[y][x]=true;
            }
    }
    assert(!blocked[h-1][12]&&!blocked[h-1][13]);
    bool seen[20][26]{};
    std::queue<std::pair<int,int>> q;q.push({12,h-1});seen[h-1][12]=true;
    while(!q.empty()){
        auto [x,y]=q.front();q.pop();
        for(auto [dx,dy]:std::array<std::pair<int,int>,4>{{{1,0},{-1,0},{0,1},{0,-1}}}){
            int a=x+dx,b=y+dy;
            if(a<0||a>=26||b<0||b>=h||blocked[b][a]||seen[b][a])continue;
            seen[b][a]=true;q.push({a,b});
        }
    }
    assert(seen[r.stop_y-r.y][r.stop_x-r.x]&&seen[h-1][13]);
    assert(int(r.seats.size())==expected);
    std::set<std::pair<int,int>> unique;
    for(auto pt:r.seats){
        int x=pt.first-r.x,y=pt.second-r.y;
        assert(x>0&&x<25&&y>0&&y<h-1&&seen[y][x]);
        assert(unique.insert(pt).second);
        for(auto prior:unique)if(prior!=pt)
            assert(std::abs(prior.first-pt.first)+std::abs(prior.second-pt.second)>=2);
    }
    // Continuous broad access, including the final approach to both doors.
    for(int y=4;y<h-1;y++)for(int x=10;x<=15;x++)assert(!blocked[y][x]);
    std::cout<<(type==Facility::auction?"MARKET":"STABLES")<<": "<<expected<<" unique accessible spots, both doors and stop reachable; "<<r.furnishing.size()<<" real non-overlapping furniture footprints; centre width >= 6 cells.\n";
}
int main(){check(Facility::auction,20,market,36);check(Facility::stables,18,stables,32);}
