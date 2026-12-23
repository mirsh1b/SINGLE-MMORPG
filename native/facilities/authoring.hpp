#pragma once
#include "../core/interior.hpp"
namespace mmo::facilities {
// All coordinates in a room author's function are LOCAL fine cells.
// Scene code converts the final native model to pixels; do not convert twice.
struct Plan {
    Interior& room;
    void prop(int x,int y,int w,int h,Furnishing kind){room.furnishing.push_back({room.x+x,room.y+y,w,h,kind});}
    void spot(int x,int y){room.seats.emplace_back(room.x+x,room.y+y);}
    void stop(int x,int y){room.stop_x=room.x+x;room.stop_y=room.y+y;}
};
void bank(Plan&);void arena(Plan&);void market(Plan&);void stables(Plan&);
void guild_office(Plan&);void citadel(Plan&);
}
