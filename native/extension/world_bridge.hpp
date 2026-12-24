#pragma once
#include "../core/world.hpp"
#include "../characters/roster.hpp"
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
    mmo::World world_{mmo::World::active_population,52,true};
    mmo::characters::Roster roster_;
    std::array<std::string,5> pockets_;
    mmo::Vec start_pos_=world_.people()[0].pos;
    double accumulated_=0;
    int* inactive_wallet(mmo::items::OwnerId owner);
    bool started_=false,pending_action_=false;
protected:
    static void _bind_methods();
public:
    Dictionary combat_state()const;
    bool combat_select(Vector2);
    bool combat_cycle();
    bool combat_auto();
    bool combat_cast(int);
    int loot_claim(int,int);
    Dictionary arena_state()const;
    bool arena_join();
    bool arena_cancel();
    Dictionary market_state()const;
    bool market_near()const;
    int market_action(String action,Dictionary data);
    Dictionary ranking_stats()const;
    Dictionary inventory_state()const;
    int inventory_action(String action,Dictionary data);
    Dictionary resident_traits(int id)const;
    Array character_slots()const;
    bool create_slot(int slot,String name,int job);
    bool enter_slot(int slot);
    bool leave_slot();
    String player_name()const;
    Dictionary snapshot();
    bool restore_snapshot(Dictionary data);
    bool choose_class(int job);
    void advance(double delta,Vector2 steer,bool action);
    bool travel(Vector2 goal);
    bool technique();
    Dictionary service_status()const;
    int service_action(int station,int action,int amount,int64_t serial);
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
