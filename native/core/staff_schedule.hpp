#pragma once
#include "terrain.hpp"

namespace mmo {
struct StaffStation {
    uint32_t id{},room_id{},actor_id{};
    Vec staff{},customer{};
    int prepare_hour{},open_hour{},close_hour{};
    bool on_duty(uint64_t tick)const {
        int h=int((8+tick/3600)%24);
        return h>=prepare_hour&&h<close_hour;
    }
    bool within_hours(uint64_t tick)const {
        int h=int((8+tick/3600)%24);
        return h>=open_hour&&h<close_hour;
    }
};
}
