#pragma once
#include "terrain.hpp"
namespace mmo {
// World-cell visibility. Camera, sprite bounds and screen coordinates never participate.
bool sight_blocker(Tile t);
bool line_of_sight(const Terrain&,Vec from,Vec to);
}
