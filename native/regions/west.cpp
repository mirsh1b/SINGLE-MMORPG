#include "authoring.hpp"
#include <algorithm>
#include <array>
#include <cstdlib>
#include <cstdint>

namespace mmo {
namespace {
enum WestSlot {
    white_fir, silver_spruce, snow_rocks, ridge, tundra, cairn,
    moss_rocks, fallen_oak, broadleaf, wildflowers, reeds, berry_bush
};
struct Shape { int width, height; bool solid; };
constexpr Shape shape[] = {
    {1,1,true},{1,1,true},{2,1,true},{3,2,true},{1,1,false},{1,1,true},
    {2,1,true},{2,1,true},{1,1,true},{1,1,false},{1,1,false},{1,1,false}
};
constexpr uint32_t Salt=0x5EED47u;
bool base(Tile t) {
    return t==Tile::grass||t==Tile::forest||t==Tile::snow||t==Tile::dirt;
}
bool near(RegionWriter& w,int x,int y,Tile t,int radius) {
    for(int r:{2,radius})for(int dx:{-r,0,r})for(int dy:{-r,0,r})
        if((dx||dy)&&w.tile(x+dx,y+dy)==t)return true;
    return false;
}
int hash(RegionWriter& w,int x,int y,uint32_t salt) {
    return int(w.noise(x,y,Salt^salt)%1000u);
}
int value_field(RegionWriter& w,int x,int y,int scale,uint32_t salt) {
    int ax=x/scale,ay=y/scale,fx=x%scale,fy=y%scale;
    // Cubic smoothstep in fixed point: patch cohesion across tile/chunk borders.
    auto fade=[scale](int q){return q*q*(3*scale-2*q)/(scale*scale);};
    fx=fade(fx);fy=fade(fy);
    auto lerp=[scale](int a,int b,int f){return (a*(scale-f)+b*f)/scale;};
    return lerp(lerp(hash(w,ax,ay,salt),hash(w,ax+1,ay,salt),fx),
                lerp(hash(w,ax,ay+1,salt),hash(w,ax+1,ay+1,salt),fx),fy);
}
bool add(RegionWriter& w,int x,int y,WestSlot s) {
    const auto f=shape[s];
    const Region expected=s<6?Region::frost:Region::green;
    for(int dy=0;dy<f.height;++dy)for(int dx=0;dx<f.width;++dx)
        if(!w.owns(x+dx,y+dy)||w.biome(x+dx,y+dy)!=expected||!base(w.tile(x+dx,y+dy)))return false;
    return w.place(x,y,int(s),f.width,f.height,f.solid);
}
bool close_site(int x,int y,int mx,int my,int radius) {
    const int dx=x-mx*SCALE,dy=y-my*SCALE;
    return dx*dx+dy*dy<=radius*radius;
}
bool protected_center(int x,int y) {
    // All authored motifs complement, not replace, sites. Never touch the
    // town cores and keep the original harvest/interaction approaches.
    return close_site(x,y,105,96,55)||close_site(x,y,50,91,55)||
           close_site(x,y,133,34,55)||close_site(x,y,119,63,12)||
           close_site(x,y,106,45,12)||close_site(x,y,87,111,12);
}
void clump(RegionWriter& w,int x,int y,WestSlot a,WestSlot b,WestSlot c) {
    add(w,x,y,a);
    for(int i=1;i<=2;++i){
        int dx=hash(w,x,y,17u+i*11u)%9-4;
        int dy=hash(w,x,y,51u+i*13u)%7-3;
        if(std::abs(dx)+std::abs(dy)<2)dx+=dx>=0?3:-3;
        if(!protected_center(x+dx,y+dy))add(w,x+dx,y+dy,i==1?b:c);
    }
}
}
void author_west(RegionWriter& w) {
    // Seeded irregular lattice, not a per-cell scan: ~12k cheap candidates
    // for the whole west/north. No objects are materialized as simulation actors.
    for(int by=9;by<143*SCALE;by+=14)for(int bx=7;bx<FW-6;bx+=14){
        int x=bx+hash(w,bx,by,1)%12-5,y=by+hash(w,bx,by,2)%12-5;
        if(!w.owns(x,y)||!base(w.tile(x,y))||protected_center(x,y))continue;
        Region r=w.biome(x,y);
        const int choice=hash(w,x,y,9);
        const int cluster=(2*value_field(w,x,y,78,3)+value_field(w,x,y,31,4))/3;
        // Narrow ribbons of riparian grass vary with coastline orientation and
        // never create faux crossing or turn a beach into a blocked avenue.
        if(near(w,x,y,Tile::water,5)){
            if(r==Region::green&&choice<680)clump(w,x,y,reeds,berry_bush,reeds);
            else if(r==Region::frost&&choice<280)add(w,x,y,snow_rocks);
            continue;
        }
        // Treat roads as distinct scenery: only occasional small accents.
        if(near(w,x,y,Tile::road,6)||near(w,x,y,Tile::paving,6)){
            if(choice<190)add(w,x,y,r==Region::frost?cairn:berry_bush);
            else if(choice<310)add(w,x,y,r==Region::frost?tundra:wildflowers);
            continue;
        }
        if(r==Region::frost){
            // Snow ridges sit mainly at the high northern arc; mixed foothill
            // spruce and white fir replace indistinct uniform shrub scattering.
            bool quarry=close_site(x,y,106,45,92);
            int high_band=26*SCALE+value_field(w,x,0,180,13)/18;
            if(y<high_band&&cluster>440&&choice<160){
                add(w,x,y,ridge);continue;
            }
            if(quarry&&choice<230){clump(w,x,y,snow_rocks,cairn,tundra);continue;}
            if(cluster>535&&choice<510){
                clump(w,x,y,(choice%2)?white_fir:silver_spruce,silver_spruce,tundra);
            }else if(choice<175){add(w,x,y,snow_rocks);}
            else if(choice<280){add(w,x,y,tundra);}
        }else if(r==Region::green){
            bool grove=close_site(x,y,87,111,122);
            bool quarry=close_site(x,y,119,63,98);
            if(quarry&&choice<260){clump(w,x,y,moss_rocks,berry_bush,wildflowers);continue;}
            int canopy=cluster+(grove?130:0)+(w.zone(x,y)==GrowthZone::forest?100:0);
            if(canopy>610&&choice<420){
                clump(w,x,y,broadleaf,berry_bush,choice%4?wildflowers:fallen_oak);
            }else if(choice<85){add(w,x,y,moss_rocks);}
            else if(choice<190&&canopy<550){clump(w,x,y,wildflowers,berry_bush,wildflowers);}
            else if(choice<230&&canopy>475){add(w,x,y,fallen_oak);}
        }
    }
}
}
