#include "world_bridge.hpp"
namespace godot {
// Culling this presentation slice never changes simulation membership or tick.
Array WorldBridge::creatures_near(Vector2 pos,double radius)const{
    Array a;const auto& pop=world_.wildlife();
    std::map<uint32_t,mmo::combat::FighterRead> rows;const auto& own=world_.people()[0];
    for(auto&u:world_.fight_units())if(u.ref.kind==mmo::combat::Kind::creature&&u.alive&&u.space==world_.combat_space(own))rows.emplace(u.ref.id,std::move(u));
    for(const auto& c:pop.living()){
        auto hit=rows.find(c.id);if(hit==rows.end())continue;
        if(mmo::distance(c.pos,{pos.x,pos.y})>radius)continue;
        Dictionary r;auto& sp=pop.species()[c.kind];
        r["id"]=int64_t(c.id);r["key"]=String::utf8(sp.key.c_str());r["name"]=String::utf8(sp.name.c_str());
        r["hp"]=hit->second.hp;r["max_hp"]=hit->second.max_hp;r["life"]=int64_t(hit->second.ref.life);r["selected"]=hit->second.ref==world_.fight_view(world_.player_ref()).selected;
        r["kind"]=c.kind;r["level"]=c.level;r["pos"]=Vector2(c.pos.x,c.pos.y);r["facing"]=c.facing;r["walking"]=c.walking;
        a.append(r);
    }return a;
}
}
