#include "residents.hpp"
namespace mmo::characters {
namespace {
constexpr std::array<ResidentIdentity,resident_count> data{{
#include "data/residents_01.inc"
#include "data/residents_02.inc"
#include "data/residents_03.inc"
#include "data/residents_04.inc"
#include "data/residents_05.inc"
}};
constexpr PlaySkills skills[]={
#include "data/play_skills.inc"
};
constexpr LevelingRoutine routines[]={
#include "data/leveling.inc"
};
static_assert(sizeof(routines)/sizeof(*routines)==resident_count);
static_assert(sizeof(skills)/sizeof(*skills)==resident_count);
static_assert(data.front().id==first_resident&&data.back().id==last_resident);
}
LevelingRoutine leveling_routine(uint32_t id){
    if(!resident(id))return {50,1800,900};
    return routines[id-first_resident];
}
PlaySkills play_skills(uint32_t id){
    if(!resident(id))return {50,50,50,50,50,50,50}; // non-resident test actors
    return skills[id-first_resident];
}
const std::array<ResidentIdentity,resident_count>& residents(){return data;}
const ResidentIdentity* resident(uint32_t id){return id>=first_resident&&id<=last_resident?&data[id-first_resident]:nullptr;}
std::string_view resident_name(uint32_t id){if(id==1)return "Герой";auto*p=resident(id);return p?p->name:"";}
}
