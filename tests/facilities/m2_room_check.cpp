#include "authoring.hpp"
#include <cassert>
#include <array>
#include <queue>
#include <set>
#include <iostream>

using namespace mmo;
using namespace mmo::facilities;
using Point=std::pair<int,int>;
int main(){
#ifdef TEST_BANK
    Interior room{2,Facility::bank,848,747,24,18,860,764,0,0,{},{}};
    Plan p{room};bank(p);constexpr int staff_y=6,customer_y=8;
#else
    Interior room{3,Facility::arena_registry,879,747,24,18,891,764,0,0,{},{}};
    Plan p{room};arena(p);constexpr int staff_y=4,customer_y=6;
#endif
    constexpr int W=24,H=18;
    std::array<std::array<unsigned char,W>,H> grid{};
    for(int y=0;y<H;++y)for(int x=0;x<W;++x){
        const bool perimeter=x==0||x==W-1||y==0||y==H-1;
        grid[y][x]=perimeter&&!(y==H-1&&(x==11||x==12))?1:0;
    }
    for(const auto& prop:room.furnishing){
        const int x=prop.x-room.x,y=prop.y-room.y;
        assert(x>0 && y>0 && x+prop.w<W && y+prop.h<H);
        assert(prop.w>0 && prop.h>0);
        const auto size=std::pair<int,int>{prop.w,prop.h};
        switch(prop.kind){
        case Furnishing::bar: assert(size==std::make_pair(5,1));break;
        case Furnishing::fireplace: assert(size==std::make_pair(2,2));break;
        case Furnishing::table:case Furnishing::cask:case Furnishing::bench:assert(size==std::make_pair(2,1));break;
        case Furnishing::wardrobe:assert(size==std::make_pair(3,2));break;
        }
        for(int dy=0;dy<prop.h;++dy)for(int dx=0;dx<prop.w;++dx){
            assert(grid[y+dy][x+dx]==0);grid[y+dy][x+dx]=2;
        }
    }
    const std::array<Point,4> dirs={Point{1,0},{-1,0},{0,1},{0,-1}};
    auto inside=[&](Point a){return a.first>=0&&a.first<W&&a.second>=0&&a.second<H;};
    auto clear=[&](Point a){return inside(a)&&grid[a.second][a.first]==0;};
    auto search=[&](Point start){
        assert(clear(start));std::set<Point> seen{start};std::queue<Point> queue;queue.push(start);
        while(!queue.empty()){
            auto a=queue.front();queue.pop();
            for(auto delta:dirs){
                Point b{a.first+delta.first,a.second+delta.second};
                if(clear(b)&&seen.insert(b).second)queue.push(b);
            }
        }
        return seen;
    };
    assert(room.seats.size()==30);
    std::set<Point> spots;
    for(const auto& spot:room.seats){
        Point local{spot.first-room.x,spot.second-room.y};
        assert(clear(local));assert(spots.insert(local).second);
        assert(local.first<=7||local.first>=16);
    }
    assert(spots.size()==30);
    assert(room.stop_x-room.x==12&&room.stop_y-room.y==customer_y);
    // Both independent door lanes must reach customer, staff and all 30 spots.
    for(int x:{11,12}){
        auto seen=search({x,17});
        assert(seen.count({12,staff_y})==1);
        assert(seen.count({12,customer_y})==1);
        for(auto spot:spots)assert(seen.count(spot)==1);
        for(int iy=customer_y;iy<=17;++iy)for(int ix:{11,12})assert(seen.count({ix,iy})==1);
        assert(seen==search({12,staff_y})); // employee can leave via either real door
        for(const auto& prop:room.furnishing){
            bool beside=false;
            for(int dy=0;dy<prop.h;++dy)for(int dx=0;dx<prop.w;++dx)
                for(auto direction:dirs)
                    beside|=seen.count({prop.x-room.x+dx+direction.first,prop.y-room.y+dy+direction.second})!=0;
            assert(beside);
        }
    }
    // Real employee and customer positions have precisely one counter cell
    // between them. Counter is blocking for locomotion but transparent to the ledger.
    assert(grid[(staff_y+customer_y)/2][12]==2);
    assert(grid[staff_y][12]==0&&grid[customer_y][12]==0);
    std::cout << "Room "<<room.id<<": 30/30 unique waiting spots, both doors reachable, "
              <<"staff/service positions legal, "<<room.furnishing.size()
              <<" non-overlapping native props, both central lanes contiguous.\n";
}
