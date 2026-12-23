#include "../core/world.hpp"
#include "../core/sight.hpp"
namespace mmo {
// M2 owns adding nonzero arena geometry branches. Overworld never treats
// arena coordinates as cells in Terrain, nor vice versa.
bool World::combat_clear(uint32_t space,Vec p)const{return space==0?terrain_.clear(p):arena_.accepts_space(space)&&arena::clear(p);}
bool World::combat_los(uint32_t space,Vec a,Vec b)const{return space==0?line_of_sight(terrain_,a,b):arena_.accepts_space(space)&&arena::los(a,b);}
std::vector<Vec> World::combat_path(uint32_t space,Vec a,Vec b)const{return space==0?terrain_.path(a,b):arena_.accepts_space(space)?arena::path(a,b):std::vector<Vec>{};}
Vec World::combat_move(uint32_t space,Vec p,Vec d)const{return space==0?terrain_.move(p,d):arena_.accepts_space(space)?arena::move(p,d):p;}
}
