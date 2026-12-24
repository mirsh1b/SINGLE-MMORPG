#pragma once
#include <cstdint>
#include <vector>
#include <utility>
#include <memory>
#include "interior.hpp"

namespace mmo {
constexpr int W=288, H=192, SCALE=8, FW=W*SCALE, FH=H*SCALE;
struct Vec {
    double x{},y{};
    Vec operator+(Vec b)const{return {x+b.x,y+b.y};}
    Vec operator-(Vec b)const{return {x-b.x,y-b.y};}
    Vec operator*(double s)const{return {x*s,y*s};}
};
enum class Tile:uint8_t { grass, forest, dirt, sand, snow, ash, water, bridge, road,
    pine, boulder, house, walls, resource, inn, cave, paving, plaza, wild_solid, room_floor=19, furniture=20 };
enum class Region:uint8_t { green, frost, frontier, desert, volcanic, sea };
enum class SiteKind:uint8_t { town, grove, quarry, cavern, inn };
struct Site {const char* name; int x,y; Region region; SiteKind kind;};
const std::vector<Site>& sites(bool with_starters=false);
inline Vec local(int x,int y){return {double(x*SCALE+SCALE/2)+.5,double(y*SCALE+SCALE/2)+.5};}
struct Building {int x,y,w,h,style;};
struct MacroNav;
class Terrain {
public:
    explicit Terrain(bool starter_layout=false);
    bool starter_layout()const{return starter_layout_;}
    const std::vector<Site>& landmarks()const{return sites(starter_layout_);}
    Tile tile(int x,int y)const;
    Region region(int x,int y)const;
    bool walkable(int x,int y)const;
    bool macro_walk(int x,int y)const;
    Tile fine(int x,int y)const;
    const std::vector<Building>& buildings()const{return buildings_;}
    const std::vector<Interior>& interiors()const{return interiors_;}
    std::vector<uint8_t> surfaces()const;
    const std::vector<uint8_t>& fine_bytes()const{return fine_;}
    bool passage(int ax,int ay,int bx,int by)const;
    bool clear(Vec p, double radius=.26)const;
    Vec move(Vec p,Vec d)const;
    std::vector<Vec> path(Vec from,Vec to)const;
    const std::vector<uint8_t>& bytes()const{return grid_;}
private:
    friend class RegionWriter;
    void regional_dress();
    bool starter_layout_=false;
    std::vector<uint8_t> grid_,fine_;
    std::vector<Building> buildings_;
    std::vector<Interior> interiors_;
    std::vector<std::pair<int,uint8_t>> under_;
    std::vector<std::pair<Vec,Vec>> roads_;
    std::shared_ptr<MacroNav> nav_; // static graph + bounded exact path memo
    void build_macro_graph();
    void detail();
    void district(const Site&);
    void village_district(const Site&);
    void city_facilities();
    bool tavern(int x,int y);
    void bridgehead();
    void fine_put(int,int,Tile);
    std::vector<Vec> approach(Vec from,Vec to)const;
    std::vector<Vec> anchored_path(Vec from,Vec to)const;
    std::vector<Vec> macro_path(Vec from,Vec to)const;
    std::vector<Vec> room_path(Vec from,Vec to,const Interior& room)const;
    void put(int x,int y,Tile t);
    void road(Vec a,Vec b);
};
uint32_t mix(uint32_t x);
double distance(Vec a,Vec b);
}
