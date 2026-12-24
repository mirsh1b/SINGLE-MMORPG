#include "terrain.hpp"
#include "atlas_topology.hpp"
#include "starter_villages.hpp"
#include <algorithm>
#include <cmath>
#include <array>

namespace mmo {
Tile Terrain::fine(int x,int y)const{
    return x>=0&&y>=0&&x<FW&&y<FH?Tile(fine_[y*FW+x]):Tile::water;
}
std::vector<uint8_t> Terrain::surfaces()const{
    auto ground=fine_;for(auto [index,value]:under_)ground[index]=value;
    return ground;
}
void Terrain::fine_put(int x,int y,Tile t){
    if(x>=0&&y>=0&&x<FW&&y<FH){
        auto& current=fine_[y*FW+x];
        if(current!=uint8_t(t)){current=uint8_t(t);if(nav_)nav_.reset();}
    }
}
bool Terrain::walkable(int x,int y)const{
    const auto t=fine(x,y);return t!=Tile::water&&t!=Tile::pine&&t!=Tile::boulder&&t!=Tile::house&&t!=Tile::walls&&t!=Tile::wild_solid&&t!=Tile::furniture;
}
void Terrain::detail(){
    fine_.resize(FW*FH);
    for(int my=0;my<H;my++)for(int mx=0;mx<W;mx++){
        Tile coarse=tile(mx,my);auto biome=region(mx,my);
        for(int j=0;j<SCALE;j++)for(int i=0;i<SCALE;i++){
            int x=mx*SCALE+i,y=my*SCALE+j;
            unsigned h=mix(x*1771+y*2917+127);
            Tile t=Tile::grass;
            if(coarse==Tile::water)t=Tile::water;
            else if(coarse==Tile::bridge)t=atlas::fine_surface(x,y)==atlas::Surface::bridge?Tile::bridge:Tile::water;
            else{
                switch(biome){
                case Region::green: t=coarse==Tile::forest||coarse==Tile::pine?Tile::forest:Tile::grass;break;
                case Region::frost:t=Tile::snow;break;
                case Region::frontier:t=Tile::dirt;break;
                case Region::desert:t=Tile::sand;break;
                case Region::volcanic:t=Tile::ash;break;
                default:t=Tile::water;break;
                }
                // Cross-shaped clear trunk corridors link real sector gateways. Canopies overhang.
                if(i!=4&&j!=4&&t!=Tile::water){
                    const bool copse=coarse==Tile::forest||coarse==Tile::pine;
                    if(coarse!=Tile::road&&h%1000<(copse?150u:biome==Region::green?52u:16u))t=(biome==Region::desert||biome==Region::volcanic)?Tile::boulder:Tile::pine;
                    else if(h%1000>991)t=Tile::boulder;
                }
            }
            fine_put(x,y,t);
        }
    }
    for(auto [a,b]:roads_){
        a=local(int(a.x),int(a.y));b=local(int(b.x),int(b.y));
        int n=int(std::ceil(distance(a,b)*2));
        for(int k=0;k<=n;k++){Vec p=a+(b-a)*(double(k)/n);
            for(int j=-2;j<=2;j++)for(int i=-2;i<=2;i++)
                if(i*i+j*j<=5&&fine(int(p.x)+i,int(p.y)+j)!=Tile::water&&fine(int(p.x)+i,int(p.y)+j)!=Tile::bridge)
                    fine_put(int(p.x)+i,int(p.y)+j,Tile::road);
        }
    }
    for(const auto&s:landmarks())if(s.kind==SiteKind::town){
        if(village_at(s.x,s.y))village_district(s);else district(s);
    }
    bridgehead();
    for(const auto&s:landmarks())if(s.kind!=SiteKind::town){
        Vec p=local(s.x,s.y);
        for(int j=-3;j<=3;j++)for(int i=-3;i<=3;i++)
            if(fine(int(p.x)+i,int(p.y)+j)!=Tile::water && fine(int(p.x)+i,int(p.y)+j)!=Tile::bridge)
            fine_put(int(p.x)+i,int(p.y)+j,(i==0&&j==0)?
                (s.kind==SiteKind::cavern?Tile::cave:s.kind==SiteKind::inn?Tile::inn:Tile::resource):Tile::dirt);
    }
    regional_dress();
}
void Terrain::district(const Site&s){
    Vec c=local(s.x,s.y);int cx=int(c.x),cy=int(c.y);
    // Native city footprints: central square, high street, courtyards and wooded outer lots.
    for(int y=cy-30;y<=cy+30;y++)for(int x=cx-38;x<=cx+38;x++){
        int dx=x-cx,dy=y-cy;
        if(fine(x,y)==Tile::water||fine(x,y)==Tile::bridge)continue;
        bool plaza=std::pow((dx+2)/11.,2)+std::pow(dy/7.,2)<1;
        bool street=std::abs(dy)<=2||std::abs(dx)<=2||std::abs(std::abs(dy)-16)<=1||std::abs(std::abs(dx)-24)<=1;
        if(plaza||street)fine_put(x,y,plaza?Tile::plaza:Tile::paving);
        else if(std::abs(dx)<=33&&std::abs(dy)<=25)
            fine_put(x,y,Tile::grass);
        if(!plaza&&!street&&x%8!=4&&y%8!=4
                &&(std::abs(dx)==17||std::abs(dx)==31)&&((dy+32)%8==3))
            fine_put(x,y,Tile::pine);
    }
    constexpr int w[]={6,6,4,4,3,3,2,4},h[]={4,4,3,3,2,2,2,3};
    auto place=[&](int sector_x,int sector_y,int style){
        int x=(s.x+sector_x)*SCALE+5,y=(s.y+sector_y)*SCALE+5;
        int a=w[style],b=h[style];
        for(int j=0;j<b;j++)for(int i=0;i<a;i++)if(fine(x+i,y+j)==Tile::water||fine(x+i,y+j)==Tile::bridge||
            fine(x+i,y+j)==Tile::room_floor||fine(x+i,y+j)==Tile::furniture||
            fine(x+i,y+j)==Tile::walls)return;
        for(int j=0;j<b;j++)for(int i=0;i<a;i++){
            int idx=(y+j)*FW+x+i;under_.push_back({idx,fine_[idx]});fine_put(x+i,y+j,Tile::house);
        }
        buildings_.push_back({x,y,a,b,style});
    };
    if(s.x==105&&s.y==96)city_facilities();
    place(-1,-1,s.region==Region::frontier||s.region==Region::volcanic?1:0);
    place(1,-1,2);
    // The existing Lipovets inn plot, not an additional city function.
    if(s.x!=105||s.y!=96||!tavern(s.x*SCALE-24,s.y*SCALE-21))place(-2,-1,3);
    place(1,0,7);place(-1,0,6);
    place(-2,0,4);place(0,0,5);place(-1,2,3);
    for(int j=-3;j<=2;j++)for(int i=-4;i<=3;i++){
        if(std::abs(i)<=2&&std::abs(j)<=2)continue;
        unsigned r=mix(s.x*23+s.y+i*311+j*713);
        if(r%5==0)continue;
        place(i,j,2+r%4);
    }
    // Hand-composed accents, from the M4 atlas footprint manifest. Styles 8–16.
    auto prop=[&](int dx,int dy,int style,int width=1){
        int x=cx+dx,y=cy+dy;
        for(int i=0;i<width;i++)if(!walkable(x+i,y)||fine(x+i,y)==Tile::bridge||fine(x+i,y)==Tile::room_floor)return;
        for(const auto& room:interiors_)if(y>room.door_y && y<=room.door_y+6 && x<=room.door_x+3 && x+width>room.door_x-3)return;
        for(int i=0;i<width;i++){
            int idx=y*FW+x+i;under_.push_back({idx,fine_[idx]});fine_put(x+i,y,Tile::house);
        }
        buildings_.push_back({x,y,width,1,style+8});
    };
    prop(-7,-3,4);prop(-2,-3,0); // castle wing
    prop(8,-5,8,2);prop(6,-1,0); // guild forecourt
    prop(-12,3,2,2);prop(-10,1,1);prop(-12,5,6,2); // grocer
    prop(-6,4,3,2);prop(-8,5,7); // fountain garden
    prop(3,3,1);prop(6,4,2,2);prop(10,4,6,2); // sunny market
    prop(-15,-4,0);prop(15,-3,5);prop(14,4,1);
    prop(-22,5,3,2);prop(-21,-3,7);prop(23,5,0);
    // Small stands of trees frame the avenue; leave its ground physically clear.
    for(auto offset:std::array<std::pair<int,int>,12>{{{-14,-8},{-15,-7},{-12,-9},
        {-11,6},{-10,7},{-9,8},{7,8},{8,10},{10,9},{12,-8},{13,-10},{14,-7}}}){
        int x=cx+offset.first,y=cy+offset.second;
        if(fine(x,y)==Tile::grass && x%8!=4 && y%8!=4)fine_put(x,y,Tile::pine);
    }

}
}
