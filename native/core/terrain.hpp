#pragma once
#include <cstdint>
#include <vector>

namespace mmo {
constexpr int W=288, H=192;
struct Vec {
    double x{},y{};
    Vec operator+(Vec b)const{return {x+b.x,y+b.y};}
    Vec operator-(Vec b)const{return {x-b.x,y-b.y};}
    Vec operator*(double s)const{return {x*s,y*s};}
};
enum class Tile:uint8_t { grass, forest, dirt, sand, snow, ash, water, bridge, road,
    pine, boulder, house, walls, resource, inn, cave };
enum class Region:uint8_t { green, frost, frontier, desert, volcanic, sea };
enum class SiteKind:uint8_t { town, grove, quarry, cavern, inn };
struct Site {const char* name; int x,y; Region region; SiteKind kind;};
const std::vector<Site>& sites();
class Terrain {
public:
    Terrain();
    Tile tile(int x,int y)const;
    Region region(int x,int y)const;
    bool walkable(int x,int y)const;
    bool clear(Vec p, double radius=.26)const;
    Vec move(Vec p,Vec d)const;
    std::vector<Vec> path(Vec from,Vec to)const;
    const std::vector<uint8_t>& bytes()const{return grid_;}
private:
    std::vector<uint8_t> grid_;
    void put(int x,int y,Tile t);
    void road(Vec a,Vec b);
};
uint32_t mix(uint32_t x);
double distance(Vec a,Vec b);
}
