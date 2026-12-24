#include "world.hpp"
#include "../items/loot.hpp"
#include "../combat/classes.hpp"
#include <algorithm>
namespace mmo {
namespace {
constexpr int capacity=120;
constexpr uint64_t regen_interval=30;
bool resource(const Site&s){return s.kind!=SiteKind::town&&s.kind!=SiteKind::inn;}
int grade(const Site&s){
    auto range=rule(growth_zone(s.region,s.x,s.y));
    return range.low?items::grade_for_level(range.low):1;
}
items::Family material(const Site&s){return s.kind==SiteKind::grove?items::Family::wood:items::Family::ore;}
}
int World::resource_stock(int i)const{
    if(i<0||size_t(i)>=resources_.size()||!resource(terrain_.landmarks()[size_t(i)]))return 0;
    const auto&n=resources_[size_t(i)];
    const uint64_t elapsed=time_>=n.regen_tick?(time_-n.regen_tick)/regen_interval:0;
    return n.stock+int(std::min<uint64_t>(uint64_t(capacity-n.stock),elapsed));
}
bool World::resource_possible(const Actor&a,int i)const{
    if(i<0||size_t(i)>=terrain_.landmarks().size())return false;
    const auto&s=terrain_.landmarks()[size_t(i)];
    if(!resource(s)||!resource_stock(i))return false;
    const auto*def=items::definition(items::def_id(material(s),grade(s)));
    return def&&a.level>=def->required_level;
}
bool World::resource_harvest(Actor&a,int i){
    if(!resource_possible(a,i))return false;
    auto&node=resources_[size_t(i)];const auto&s=terrain_.landmarks()[size_t(i)];const int cost=s.kind==SiteKind::cavern?12:7;
    if(a.energy<cost)return false;
    const auto own=owner(a);
    if(!gear_.inventory(own)){
        if(a.id!=1||!gear_.create_owner(own,int(a.job)))return false;
        sync_equipment(a);
    }
    const auto def=items::def_id(material(s),grade(s));
    if(!gear_.grant_many(own,def,items::Quality::common,1))return false;
    node.stock=resource_stock(i)-1;node.regen_tick+=((time_-node.regen_tick)/regen_interval)*regen_interval;
    a.energy-=cost;++a.actions;a.intent=Intent::gather;
    grant_xp(a,combat::xp_for_harvest(a.level,items::definition(def)->required_level,1));return true;
}
}
