#pragma once
#include "terrain.hpp"

namespace mmo::atlas {
// Pure macro coordinates. These authored symbols are compiled with the game;
// the simulator works headlessly without Godot, PNG decoding or asset I/O.
inline constexpr const char *map[H]={
#include "atlas_coast.inc"
};
inline char symbol(int x,int y){
    return x>=0 && y>=0 && x<W && y<H ? map[y][x] : '~';
}
enum class Surface : uint8_t {dry=0,sea=1,river=2,bridge=3};
inline Surface surface(int x,int y){
    switch(symbol(x,y)){
    case '~':return Surface::sea;
    case 'r':return Surface::river;
    case '+':return Surface::bridge;
    default:return Surface::dry;
    }
}
inline Region biome(int x,int y){
    switch(symbol(x,y)){
    case '~':return Region::sea;
    case 'n':return Region::frost;
    case 'd':return Region::desert;
    case 'f':return Region::frontier;
    case 'v':return Region::volcanic;
    default:return Region::green; // River surface and bridge are picked first.
    }
}
}
