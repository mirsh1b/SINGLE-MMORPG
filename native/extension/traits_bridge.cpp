#include "world_bridge.hpp"
#include "../combat/personality.hpp"
namespace godot {
Dictionary WorldBridge::resident_traits(int id)const{
    Dictionary d;if(id<2||size_t(id)>world_.people().size())return d;
    const auto p=mmo::combat::ai::personality(world_.seed(),uint32_t(id));
    d["version"]=int(p.version);d["bravery"]=int(p.bravery);d["greed"]=int(p.greed);
    d["caution"]=int(p.caution);d["sociability"]=int(p.sociability);d["trade"]=int(p.trade);
    d["exploring"]=int(p.exploring);d["tavern"]=int(p.tavern);d["farming"]=int(p.farming);
    return d;
}
}
