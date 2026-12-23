#pragma once
#include "../core/world.hpp"
#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/variant/packed_byte_array.hpp>
#include <godot_cpp/variant/packed_float32_array.hpp>
#include <godot_cpp/variant/array.hpp>
#include <godot_cpp/variant/dictionary.hpp>
#include <godot_cpp/variant/packed_vector2_array.hpp>
#include <godot_cpp/variant/vector2.hpp>

namespace godot {
class WorldBridge : public RefCounted {
    GDCLASS(WorldBridge, RefCounted)
    mmo::World world_{8};
    double accumulated_=0;
    bool started_=false,pending_action_=false;
protected:
    static void _bind_methods();
public:
    bool choose_class(int job);
    void advance(double delta,Vector2 steer,bool action);
    bool travel(Vector2 goal);
    bool technique();
    int cooldown()const;
    PackedByteArray terrain()const;
    PackedByteArray regions()const;
    PackedByteArray fine_terrain()const;
    Array buildings()const;
    Dictionary zone_at(Vector2 position)const;
    Array interiors()const;
    PackedByteArray surfaces()const;
    PackedVector2Array preview_route(Vector2 goal)const;
    PackedFloat32Array actors()const;
    Array creatures_near(Vector2 position,double radius)const;
    Array landmarks()const;
    int64_t ticks()const;
};
}
