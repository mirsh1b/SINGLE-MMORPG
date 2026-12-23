#include "authoring.hpp"

namespace mmo::facilities {
void market(Plan& p) {
    // Large public market. Six open-sided stalls along a broad stone avenue;
    // a separate north auction counter leaves the central axis unobstructed.
    for(int y:{4,10,15}) for(int x:{2,18}){
        p.prop(x,y,6,2,Furnishing::bar);
        for(int dx:{1,3,5}){
            p.spot(x+dx,y-1);
            p.spot(x+dx,y+2);
        }
    }
    p.prop(10,2,6,2,Furnishing::bar); // future auction counter
    p.prop(1,1,1,2,Furnishing::wardrobe);
    p.prop(24,1,1,2,Furnishing::wardrobe);
    p.prop(8,3,1,1,Furnishing::cask);
    p.prop(17,3,1,1,Furnishing::cask);
    p.prop(8,16,2,2,Furnishing::table);
    p.prop(16,16,2,2,Furnishing::table);
    // 36 distinct standing positions, with two tiles between neighbours.
    // Entrance and its waiting/interaction point never occupy the stalls.
    p.stop(12,17);
}
}
