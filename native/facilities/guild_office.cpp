#include "authoring.hpp"

namespace mmo::facilities {
void guild_office(Plan& p) {
    // Separate civic office: reception and long registry counter, open
    // consultation tables, book archives and comfortable waiting areas.
    // Main corridor (local x11..15) and south double portal stay entirely clear.
    p.prop(3,3,7,2,Furnishing::bar);
    p.prop(17,2,2,3,Furnishing::wardrobe);
    p.prop(20,2,2,3,Furnishing::wardrobe);
    p.prop(23,2,1,3,Furnishing::wardrobe);
    p.prop(4,8,2,2,Furnishing::table);
    p.prop(19,8,2,2,Furnishing::table);
    p.prop(4,13,2,2,Furnishing::table);
    p.prop(19,13,2,2,Furnishing::table);
    p.prop(1,11,1,3,Furnishing::bench);
    p.prop(24,11,1,3,Furnishing::bench);
    p.prop(12,2,2,2,Furnishing::fireplace); // display hearth, no service
    // Fifteen waiting positions per wing, not invented citizens or seats
    // with an economic effect. Each is a physically walkable cell centre.
    for(int y:{6,10,16}){
        for(int x:{2,4,6,8,10})p.spot(x,y);
        for(int x:{16,18,20,22,23})p.spot(x,y);
    }
    p.stop(7,6);
}
}
