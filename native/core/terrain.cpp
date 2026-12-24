#include "terrain.hpp"
#include "atlas_topology.hpp"
#include "starter_villages.hpp"
#include <algorithm>
#include <cmath>

namespace mmo {
uint32_t mix(uint32_t x){x^=x>>16;x*=0x7feb352du;x^=x>>15;x*=0x846ca68bu;return x^(x>>16);}
double distance(Vec a,Vec b){return std::hypot(a.x-b.x,a.y-b.y);}
const std::vector<Site>& sites(bool with_starters){
    static const std::vector<Site> s={
        {"Липовец",105,96,Region::green,SiteKind::town},
        {"Дубравин",50,91,Region::green,SiteKind::town},
        {"Каменный двор",119,63,Region::green,SiteKind::quarry},
        {"Сосновый бор",87,111,Region::green,SiteKind::grove},
        {"Северград",133,34,Region::frost,SiteKind::town},
        {"Ледяной рудник",106,45,Region::frost,SiteKind::quarry},
        {"Рубеж",181,96,Region::frontier,SiteKind::town},
        {"Крепостная шахта",194,79,Region::frontier,SiteKind::cavern},
        {"Златогор",218,139,Region::desert,SiteKind::town},
        {"Оазис",189,150,Region::desert,SiteKind::inn},
        {"Янтарные копи",236,116,Region::desert,SiteKind::quarry},
        {"Пепельная застава",219,47,Region::volcanic,SiteKind::town},
        {"Угольная пещера",235,57,Region::volcanic,SiteKind::cavern},
        {"Прибрежск",126,157,Region::green,SiteKind::town},
        {"Речная роща",153,136,Region::frontier,SiteKind::grove}
    };
    static const std::vector<Site> expanded=[]{
        auto all=s;for(const auto&v:starter_villages)all.push_back(v.site);return all;
    }();
    return with_starters?expanded:s;
}
Region Terrain::region(int x,int y)const{
    return atlas::biome(x,y);
}
Terrain::Terrain(bool starter_layout):starter_layout_(starter_layout),grid_(W*H){
    for(int y=0;y<H;++y)for(int x=0;x<W;++x){
        const auto r=region(x,y);
        const auto h=mix(uint32_t(y*W+x+1701));
        Tile t=Tile::grass;
        switch(r){
        case Region::green:t=h%100<17?Tile::forest:Tile::grass;
            if(h%1000<63)t=Tile::pine;else if(h%1000>972)t=Tile::boulder;break;
        case Region::frost:t=h%100<74?Tile::snow:Tile::dirt;
            if(h%1000<75)t=Tile::boulder;else if(h%1000>965)t=Tile::pine;break;
        case Region::frontier:t=h%100<64?Tile::dirt:Tile::grass;
            if(h%1000<36)t=Tile::pine;else if(h%1000>950)t=Tile::boulder;break;
        case Region::desert:t=Tile::sand;if(h%1000<40)t=Tile::boulder;break;
        case Region::volcanic:t=Tile::ash;if(h%1000<78)t=Tile::boulder;break;
        case Region::sea:t=Tile::water;break;
        }
        const auto water=atlas::surface(x,y);
        if(water==atlas::Surface::river||water==atlas::Surface::sea)t=Tile::water;
        else if(water==atlas::Surface::bridge)t=Tile::bridge;
        put(x,y,t);
    }
    // A continuous road lattice; bridges are explicit physical tiles, never a teleport.
    const std::vector<std::pair<Vec,Vec>> links={
        {{50,91},{105,96}},{{105,96},{135,96}},{{135,96},{181,96}},{{181,96},{194,79}},
        {{105,96},{87,111}},{{105,96},{119,63}},{{119,63},{133,34}},{{119,63},{106,45}},
        {{119,63},{171,63}},{{171,63},{194,70}},{{194,70},{217,72}},
        {{217,72},{221,70}},{{221,70},{225,62}},{{225,62},{219,47}},{{219,47},{235,57}},
        {{181,96},{171,136}},{{171,136},{218,139}},{{218,139},{236,116}},{{218,139},{189,150}},
        {{105,96},{126,157}},{{126,157},{129,136}},{{129,136},{171,136}},{{171,136},{153,136}}
    };
    for(const auto &[a,b]:links)road(a,b);
    for(const auto&s:landmarks()){
        for(int dy=-5;dy<=5;++dy)for(int dx=-6;dx<=6;++dx){
            int x=s.x+dx,y=s.y+dy;
            if(tile(x,y)==Tile::water||tile(x,y)==Tile::bridge)continue;
            if(!macro_walk(x,y))put(x,y,region(x,y)==Region::desert?Tile::sand:Tile::dirt);
            if(std::abs(dx)<=1||std::abs(dy)<=1)put(x,y,Tile::road);
        }
        put(s.x,s.y,s.kind==SiteKind::town||s.kind==SiteKind::inn?Tile::inn:
                       s.kind==SiteKind::cavern?Tile::cave:Tile::resource);
        if(s.kind==SiteKind::town){
            for(int dy:{-4,4})for(int dx:{-4,-2,3,5})put(s.x+dx,s.y+dy,Tile::house);
            for(int dx=-6;dx<=6;++dx)if(std::abs(dx)>1){put(s.x+dx,s.y-6,Tile::walls);put(s.x+dx,s.y+6,Tile::walls);}
        }else if(s.kind==SiteKind::cavern){
            for(int dx=-2;dx<=2;++dx)put(s.x+dx,s.y-2,Tile::boulder);
        }
    }
    detail();
    build_macro_graph();
}
Tile Terrain::tile(int x,int y)const{
    return x>=0&&y>=0&&x<W&&y<H?Tile(grid_[y*W+x]):Tile::water;
}
void Terrain::put(int x,int y,Tile t){
    if(x<0||y<0||x>=W||y>=H)return;
    const auto water=atlas::surface(x,y);
    // No town facade, inn or road can accidentally fill open water.
    if(water==atlas::Surface::sea||water==atlas::Surface::river)t=Tile::water;
    if(water==atlas::Surface::bridge)t=Tile::bridge;
    grid_[y*W+x]=uint8_t(t);
}
bool Terrain::macro_walk(int x,int y)const{
    const auto t=tile(x,y);return t!=Tile::water&&t!=Tile::pine&&t!=Tile::boulder&&t!=Tile::house&&t!=Tile::walls;
}
void Terrain::road(Vec a,Vec b){
    roads_.push_back({a,b});
    int n=int(std::ceil(distance(a,b)*2));
    for(int k=0;k<=n;++k){
        Vec p=a+(b-a)*(double(k)/std::max(n,1));
        for(int dy=-1;dy<=1;++dy)for(int dx=-1;dx<=1;++dx){
            int x=int(p.x)+dx,y=int(p.y)+dy;
            if(tile(x,y)!=Tile::water&&tile(x,y)!=Tile::bridge)put(x,y,Tile::road);
        }
    }
}
bool Terrain::clear(Vec p,double r)const{
    for(double dx:{-r,r})for(double dy:{-r,r})
        if(!walkable(int(std::floor(p.x+dx)),int(std::floor(p.y+dy))))return false;
    return true;
}
Vec Terrain::move(Vec p,Vec d)const{
    const int steps=std::max(1,int(std::ceil(std::max(std::abs(d.x),std::abs(d.y))/.18)));
    Vec delta=d*(1.0/steps);
    for(int i=0;i<steps;++i){
        Vec x{p.x+delta.x,p.y};if(clear(x))p=x;
        Vec y{p.x,p.y+delta.y};if(clear(y))p=y;
    }return p;
}
}
