#include "../native/core/atlas_topology.hpp"
#include "../native/core/world.hpp"
#include <array>
#include <cassert>
#include <cmath>
#include <iostream>
#include <queue>
using namespace mmo;
bool island_connected(bool with_causeway){
    std::array<bool,W*H> seen{};
    std::queue<int> q;
    q.push(96*W+105);seen[q.front()]=true;
    while(!q.empty()){
        int n=q.front();q.pop();
        if(n==47*W+219)return true;
        for(auto d:std::array<std::pair<int,int>,4>{{{1,0},{-1,0},{0,1},{0,-1}}}){
            int x=n%W+d.first,y=n/W+d.second;
            if(x<0||y<0||x>=W||y>=H||seen[y*W+x])continue;
            auto s=atlas::surface(x,y);
            if(s==atlas::Surface::river||s==atlas::Surface::sea)continue;
            if(s==atlas::Surface::bridge && x>=217 && y>=60 && y<=72 && !with_causeway)continue;
            seen[y*W+x]=true;q.push(y*W+x);
        }
    }
    return false;
}
int main(){
    Terrain t;
    std::array<int,4> count{};
    for(int y=0;y<H;y++)for(int x=0;x<W;x++){
        auto water=atlas::surface(x,y);count[int(water)]++;
        if(water==atlas::Surface::dry)continue;
        auto want=water==atlas::Surface::bridge?Tile::bridge:Tile::water;
        assert(t.tile(x,y)==want);
        for(int j=0;j<SCALE;j++)for(int i=0;i<SCALE;i++){
            int fx=x*SCALE+i,fy=y*SCALE+j;
            bool central=water==atlas::Surface::bridge&&x>=142&&x<=149&&y>=95&&y<=97;
            bool expect_walk=water==atlas::Surface::bridge&&(!central||(fy>=764&&fy<780));
            assert(t.fine(fx,fy)==(expect_walk?Tile::bridge:Tile::water));
            assert(t.walkable(fx,fy)==expect_walk);
        }
    }
    int wolf_deck=0;
    for(int y=95*SCALE;y<98*SCALE;y++)for(int x=142*SCALE;x<150*SCALE;x++)wolf_deck+=t.fine(x,y)==Tile::bridge;
    assert(wolf_deck==384); // 24 by 16, room for a nominal 30v30 muster
    assert(!island_connected(false)&&island_connected(true));
    assert(t.region(219,47)==Region::volcanic&&t.region(235,57)==Region::volcanic);
    assert(t.region(190,54)!=Region::volcanic); // not a rectangular biome
    assert(atlas::surface(144,96)==atlas::Surface::bridge);
    // The usual game entry and movement command on the real terrain; no
    // relocation/save editing. Limit every displacement to walking speed.
    World world(0);
    const Vec goal=local(219,47);
    assert(world.go_to(goal));
    Vec prior=world.people()[0].pos;
    int crossed_river=0,crossed_strait=0,ticks=0;
    for(;ticks<10000 && distance(prior,goal)>.2;ticks++){
        world.tick();Vec pos=world.people()[0].pos;
        assert(distance(prior,pos)<=stats(Job::warrior,1).speed*World::step_seconds+.00001);
        assert(t.clear(pos));
        const int x=int(pos.x)/SCALE,y=int(pos.y)/SCALE;
        if(t.tile(x,y)==Tile::bridge){
            if(x>=217&&y>=60&&y<=72)crossed_strait++;
            else crossed_river++;
        }
        prior=pos;
    }
    assert(distance(prior,goal)<.25 && crossed_strait>0 && crossed_river>0);
    std::cout<<"Atlas: "<<count[0]<<" dry, "<<count[1]<<" sea, "<<count[2]<<" river, "<<count[3]<<" deck sectors. "
             <<"Volcanic island unreachable without deck; actual walker crossed river ("<<crossed_river<<" ticks), then strait ("
             <<crossed_strait<<" ticks), arrived in "<<ticks/10.<<" simulated seconds.\n";
}
