#pragma once
#include "ai.hpp"

namespace mmo::combat::ai::detail {
bool mob_target_eligible(const Unit&,const Unit&,const Context&,const MobProfile&);
const Unit* assist_victim(const Unit&,Ref leader,const Context&,const MobProfile&);
const Unit* recruit_assistant(Brain&,const Unit&,const Context&,const MobProfile&);
// One wing per active same-den, same-target cohort. Role is derived from the
// frozen tick snapshot; no new persistent state or stat multipliers.
const Unit* formation_anchor(const Unit&,const Unit& target,const Context&,const MobProfile&);
bool flank_point(const Unit& target,const Unit& anchor,const MobProfile&,Point);
bool flank_position(const Unit&,const Unit& target,const Unit& anchor,const Context&,const MobProfile&,Point&);
}
