#pragma once
#include <cstdint>
#include <vector>
#include <utility>

namespace mmo {
enum class Facility:uint8_t { guild_citadel, auction, arena_registry, bank, tavern, stables, guild_office };
enum class Furnishing:uint8_t { bar, fireplace, table, wardrobe, cask, bench };
struct RoomProp {int x,y,w,h; Furnishing kind;};
struct Interior {
    uint32_t id{};
    Facility type{};
    int x{},y{},w{},h{},door_x{},door_y{};
    int stop_x{},stop_y{};
    std::vector<std::pair<int,int>> seats;
    std::vector<RoomProp> furnishing;
    bool contains(double px,double py)const {
        return px>=x && px<x+w && py>=y && py<y+h;
    }
};
}
