#include "world_bridge.hpp"
namespace godot {
// Culling this presentation slice never changes simulation membership or tick.
Array WorldBridge::creatures_near(Vector2 pos,double radius)const{
    Array a;const auto& pop=world_.wildlife();
    for(const auto& c:pop.living()){
        if(mmo::distance(c.pos,{pos.x,pos.y})>radius)continue;
        Dictionary r;auto& sp=pop.species()[c.kind];
        r["id"]=int64_t(c.id);r["key"]=String::utf8(sp.key.c_str());r["name"]=String::utf8(sp.name.c_str());
        r["kind"]=c.kind;r["level"]=c.level;r["pos"]=Vector2(c.pos.x,c.pos.y);r["facing"]=c.facing;r["walking"]=c.walking;
        a.append(r);
    }return a;
}
}
