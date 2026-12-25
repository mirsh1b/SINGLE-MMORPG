#include "world_bridge.hpp"
#include "../combat/personality.hpp"
#include "../characters/residents.hpp"
namespace godot {
Dictionary WorldBridge::resident_traits(int id)const{
    Dictionary d;if(id<2||size_t(id)>world_.people().size())return d;
    const auto p=mmo::combat::ai::personality(world_.seed(),uint32_t(id));
    d["version"]=int(p.version);d["bravery"]=int(p.bravery);d["greed"]=int(p.greed);
    d["caution"]=int(p.caution);d["sociability"]=int(p.sociability);d["trade"]=int(p.trade);
    d["exploring"]=int(p.exploring);d["tavern"]=int(p.tavern);d["farming"]=int(p.farming);
    if(const auto* r=mmo::characters::resident(uint32_t(id))){
        auto s=mmo::characters::play_skills(r->id);
        d["reaction"]=s.reaction;d["positioning"]=s.positioning;d["rotation"]=s.rotation;
        d["resources"]=s.resources;d["tactics"]=s.tactics;d["teamwork"]=s.teamwork;d["persistence"]=s.persistence;
        auto plan=mmo::characters::leveling_routine(r->id);
        d["leveling_pace"]=plan.pace;
        d["break_percent"]=(100*plan.break_ticks()+plan.period_ticks/2)/plan.period_ticks;
        d["ambition"]=r->ambition;d["thrift"]=r->thrift;d["trust"]=r->trust;d["pvp"]=r->pvp;d["craft"]=r->craft;
        d["village"]=r->village;d["login_ordinal"]=r->login_ordinal;
    }
    return d;
}
}
