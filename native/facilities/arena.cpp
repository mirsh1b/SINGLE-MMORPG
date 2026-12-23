#include "authoring.hpp"

namespace mmo::facilities {
void arena(Plan& p) {
    // The arena registry is a staffed reception hall, not a battlefield.
    // No combat, PvP teleport or matchmaking is implied by this geometry.
    p.prop(10,5,5,1,Furnishing::bar);
    p.stop(12,6);
    // Administrative records, crest storage, and a registrar's table in the
    // back half. Both sides of the actual registration desk are reachable.
    p.prop(10,1,3,2,Furnishing::wardrobe);
    p.prop(2,1,2,2,Furnishing::fireplace);
    p.prop(20,1,2,2,Furnishing::fireplace);
    p.prop(6,2,2,1,Furnishing::cask);
    p.prop(16,2,2,1,Furnishing::cask);
    p.prop(4,4,2,1,Furnishing::table);
    p.prop(18,4,2,1,Furnishing::table);
    p.prop(1,6,2,1,Furnishing::bench);
    p.prop(21,6,2,1,Furnishing::bench);
    // Two marked wings of 15, with no intrusive furniture or fake spectators.
    for (int y : {8,10,12,14,16}) {
        for (int x : {3,5,7,16,18,20}) p.spot(x,y);
    }
}
}
