#pragma once
#include "terrain.hpp"
namespace mmo {
// Called only after original-coordinate validation against the actual legacy
// terrain. Keep unchanged points byte-for-byte; repair no more than a nearby
// new village building footprint, never move an old identity arbitrarily.
bool repair_layout_point(const Terrain& legacy,const Terrain& upgraded,Vec&);
}
