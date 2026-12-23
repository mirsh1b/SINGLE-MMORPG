#include "authoring.hpp"

namespace mmo::facilities {
void stables(Plan& p) {
    // Four generous stalls. A central 8-cell aisle serves both ordinary
    // and future large mounts; no animal/ownership mechanics are implied.
    for(int y:{2,9})for(int x:{2,18}){
        p.prop(x,y,6,2,Furnishing::bar); // timber feed + water trough
        for(int dx:{0,2,4,6}){
            p.spot(x+dx,y+2);
            p.spot(x+dx,y+4);
        }
    }
    // Real solid divider fences between the pens; open ends face the aisle.
    for(int x:{1,5,17,21})p.prop(x,8,4,1,Furnishing::bench);
    p.prop(8,1,1,2,Furnishing::wardrobe);
    p.prop(17,1,1,2,Furnishing::wardrobe);
    p.prop(1,1,1,1,Furnishing::cask);
    p.prop(24,1,1,1,Furnishing::cask);
    p.prop(2,15,2,2,Furnishing::table);   // stacked hay
    p.prop(21,15,2,2,Furnishing::table);
    p.stop(12,15);
}
}
