#include "authoring.hpp"

namespace mmo::facilities {
void bank(Plan& p) {
    // All coordinates are local to the 24 x 18 room.
    // The customer's arrival cell and the banker's scheduled station
    // are on opposite sides of the actual colliding cashier counter.
    p.prop(10,7,5,1,Furnishing::bar);
    p.stop(12,8);

    // Back-office security suite, keeping both sides of the desk open.
    p.prop(10,1,3,2,Furnishing::wardrobe);
    p.prop(2,1,2,2,Furnishing::fireplace);
    p.prop(20,1,2,2,Furnishing::fireplace);
    p.prop(6,2,2,1,Furnishing::cask);
    p.prop(16,2,2,1,Furnishing::cask);
    p.prop(4,4,2,1,Furnishing::table);
    p.prop(18,4,2,1,Furnishing::table);

    // Benches to the sides are physical props, separate from waiting spots.
    p.prop(1,6,2,1,Furnishing::bench);
    p.prop(21,6,2,1,Furnishing::bench);

    // Two wings, each has 15 individually reachable, unoccupied waiting cells.
    // Wide 3-cell central walkway and transversal routes are not decorated as
    // obstacles. The public queue does not obstruct the door.
    for (int y : {8,10,12,14,16}) {
        for (int x : {3,5,7,16,18,20}) p.spot(x,y);
    }
}
}
