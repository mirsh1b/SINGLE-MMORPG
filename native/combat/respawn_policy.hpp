#pragma once
#include "ai.hpp"
namespace mmo::combat::ai {
// Actual data from start-of-event world positions/status, not camera, UI
// visibility, fake population estimate or a count of all residents in region.
struct GrinderSample {
    Ref ref{};
    uint32_t space=0;
    Point pos{};
    int level=1;
    bool alive=false,engaged=false; // actual attack/cast/chase toward this den
    int target_den=-1;
};
unsigned active_grinders(const std::vector<GrinderSample>&,int den,Point center,int radius,
                         int low_level,int high_level);
unsigned adaptive_respawn_ticks(unsigned base_ticks,unsigned grinders);
}
