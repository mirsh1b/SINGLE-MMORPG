#pragma once
#include "../core/terrain.hpp"
#include <vector>

namespace mmo::arena {
// Separate fine-cell arena space beyond the existing continent. Every duel
// uses identical geometry, isolated by its unique World/FighterView.space.
inline constexpr int origin_x=FW+104,origin_y=FH+104;
inline constexpr int width=24,height=18;
Vec spawn(bool right);
bool cell_clear(int local_x,int local_y);
bool clear(Vec,double radius=.26);
Vec move(Vec,Vec delta);
bool los(Vec,Vec);
std::vector<Vec> path(Vec,Vec);
}
