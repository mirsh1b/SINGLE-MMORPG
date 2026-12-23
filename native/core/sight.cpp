#include "sight.hpp"
#include <algorithm>
#include <cmath>
#include <limits>
namespace mmo {
bool sight_blocker(Tile t){
    return t==Tile::house||t==Tile::walls||t==Tile::pine||t==Tile::boulder||
           t==Tile::wild_solid||t==Tile::furniture;
}
bool line_of_sight(const Terrain&t,Vec a,Vec b){
    auto within=[](Vec p){return std::isfinite(p.x)&&std::isfinite(p.y)&&p.x>=0&&p.x<FW&&p.y>=0&&p.y<FH;};
    if(!within(a)||!within(b))return false;
    int x=int(a.x),y=int(a.y),end_x=int(b.x),end_y=int(b.y);
    auto open=[&](int i,int j){return i>=0&&i<FW&&j>=0&&j<FH&&!sight_blocker(t.fine(i,j));};
    if(!open(x,y)||!open(end_x,end_y))return false;
    double dx=b.x-a.x,dy=b.y-a.y;
    int sx=(dx>0)-(dx<0),sy=(dy>0)-(dy<0);
    double inf=std::numeric_limits<double>::infinity();
    double tx=sx?(sx>0?(x+1-a.x)/dx:(x-a.x)/dx):inf;
    double ty=sy?(sy>0?(y+1-a.y)/dy:(y-a.y)/dy):inf;
    double ix=sx?std::abs(1/dx):inf,iy=sy?std::abs(1/dy):inf;
    while(x!=end_x||y!=end_y){
        if(x==end_x){y+=sy;ty+=iy;}
        else if(y==end_y){x+=sx;tx+=ix;}
        else if(std::abs(tx-ty)<1e-10){
            // Closed diagonal corner cannot be shot through from either side.
            if(!open(x+sx,y)||!open(x,y+sy))return false;
            x+=sx;y+=sy;tx+=ix;ty+=iy;
        }else if(tx<ty){x+=sx;tx+=ix;}else{y+=sy;ty+=iy;}
        if(!open(x,y))return false;
    }
    return true;
}
}
