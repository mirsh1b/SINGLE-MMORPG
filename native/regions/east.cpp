#include "authoring.hpp"
#include <algorithm>
#include <array>
#include <cmath>

namespace mmo {
namespace {
struct Stamp {
    int id, width;
    bool solid;
};
constexpr std::array<Stamp,12> props{{
    {0,2,true}, {1,1,true}, {2,1,false}, {3,2,true}, {4,1,true},
    {5,1,false}, {6,1,false}, {7,2,true}, {8,2,true}, {9,1,true},
    {10,2,true}, {11,1,true}
}};
bool wet(const RegionWriter& w,int x,int y,int radius=6) {
    // Cardinal surface tests are bounded to preserve fast generation. Query the
    // authoritative fine grid rather than the atlas picture.
    for(int r=2;r<=radius;r+=2) {
        if(w.tile(x+r,y)==Tile::water || w.tile(x-r,y)==Tile::water ||
           w.tile(x,y+r)==Tile::water || w.tile(x,y-r)==Tile::water) return true;
    }
    return false;
}
bool stamp(RegionWriter& w,int x,int y,int id) {
    if(!w.owns(x,y)) return false;
    const auto p=props[id];
    return w.place(x,y,p.id,p.width,1,p.solid);
}
bool around(int x,int y,int mx,int my,int r) {
    const int dx=x-mx*8-4,dy=y-my*8-4;
    return dx*dx+dy*dy<=r*r;
}
int palette(const RegionWriter& w,int x,int y,uint32_t h) {
    const auto biome=w.biome(x,y);
    const int my=y/8;
    const bool shore=wet(w,x,y);
    switch(biome) {
    case Region::green:
        if(my<143) return -1;
        if(shore) return h%4?11:6;
        return h%7<6?7:2;
    case Region::frontier:
        if(shore) return h%3?6:11;
        // Red barren frontier east of Рубеж. Named geography unchanged;
        // danger/PvP is a separate future gameplay layer.
        if(w.zone(x,y)==GrowthZone::cursed)return h%5<2?9:h%5<4?1:3;
        return h%6<3?0:h%6==3?1:h%6==4?2:3;
    case Region::desert:
        // Date palms follow the oasis rather than carpet the open desert.
        if(around(x,y,189,150,76) || (shore&&h%5==0))
            return h%7<4?4:h%7<6?6:5;
        return h%5<2?3:h%5<4?5:2;
    case Region::volcanic:
        return h%7<4?8:h%7<6?9:10;
    default: return -1;
    }
}
int priority(const RegionWriter& w,int x,int y) {
    const auto biome=w.biome(x,y);
    const int mx=x/8,my=y/8;
    // Macro clusters fill believable stands without scattering uniformly.
    // Two bands produce forest pockets and basalt ridges with open meadows.
    const auto group=w.noise(mx/3,my/3,0xe29d3u)%100;
    switch(biome) {
    case Region::green:
        return group<48?86:25;
    case Region::frontier:
        return w.zone(x,y)==GrowthZone::cursed?42:group<46?62:20;
    case Region::desert:
        return around(x,y,189,150,76)?88:group<24?37:11;
    case Region::volcanic:
        return group<45?70:22;
    default: return 0;
    }
}
// Pockets along landmarks with sparing positions outside district cores.
// Each region has an unmistakable material language, but large routes remain.
void framing(RegionWriter& w,int mx,int my,int radius,int salt) {
    for(int i=0;i<96;i++){
        auto h=w.noise(mx*8+i,my*8-i,uint32_t(salt));
        int dx=int(h%uint32_t(radius*2+1))-radius;
        int dy=int((h>>16)%uint32_t(radius*2+1))-radius;
        int d2=dx*dx+dy*dy;
        if(d2<radius*radius/4||d2>radius*radius)continue;
        int x=mx*8+4+dx,y=my*8+4+dy;
        if(!w.owns(x,y))continue;
        int id=palette(w,x,y,h);
        if(id>=0)stamp(w,x,y,id);
    }
}
}

void author_east(RegionWriter& w) {
    // First-hand landmark margins. Core streets, building lots and all
    // macro gateways stay owned by the terrain writer rather than this pass.
    framing(w,181,96,60,101); // Рубеж
    framing(w,218,139,60,102); // Златогор
    framing(w,189,150,46,103); // Оазис
    framing(w,219,47,63,104); // Пепельная застава
    framing(w,126,157,60,105); // Прибрежск
    framing(w,153,136,35,106); // Речная роща
    framing(w,235,57,38,107); // Угольная пещера
    framing(w,194,79,31,108); // Крепостная шахта
    framing(w,236,116,43,109); // Янтарные копи

    // One meaningful probe per 8x8 macro tile. ~18k land candidate anchors,
    // never a dense scan of the 3.5 million fine tiles.
    for(int my=0;my<H;my++)for(int mx=0;mx<W;mx++) {
        if(w.count()>=5800)return;
        auto h=w.noise(mx,my,0x1e57u);
        int x=mx*SCALE+1+int(h%6),y=my*SCALE+1+int((h>>12)%6);
        if(!w.owns(x,y))continue;
        if(int((h>>20)%100)>=priority(w,x,y))continue;
        int id=palette(w,x,y,h);
        if(id<0)continue;
        const bool ok=stamp(w,x,y,id);
        // One companion by a visible copse or oasis, not on road/bridge:
        // writer validates the footprint and rejects conflicting requests.
        if(ok && (h>>8)%9==0 && w.count()<5800){
            int nx=x+(h&1?3:-3),ny=y+(h&2?2:-2);
            if(w.owns(nx,ny)&&w.biome(nx,ny)==w.biome(x,y)){
                int detail=palette(w,nx,ny,w.noise(nx,ny,0xafe4u));
                if(detail>=0)stamp(w,nx,ny,detail);
            }
        }
    }
}
}
