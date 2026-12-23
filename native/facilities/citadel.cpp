#include "authoring.hpp"
namespace mmo::facilities {
void citadel(Plan& p){
    // Throne and two alcoves face the long public processional aisle.
    p.prop(13,2,6,3,Furnishing::bar);
    p.prop(3,3,2,2,Furnishing::fireplace);p.prop(27,3,2,2,Furnishing::fireplace);
    p.prop(3,7,2,2,Furnishing::wardrobe);p.prop(27,7,2,2,Furnishing::wardrobe);
    for(int y:{8,14})for(int x:{6,23})p.prop(x,y,3,2,Furnishing::table);
    for(int y:{11,18})for(int x:{4,24})p.prop(x,y,4,1,Furnishing::bench);
    p.stop(16,6);
    for(int y:{8,10,12,14,16,18})for(int x:{10,12,14,18,20,22})p.spot(x,y);
}
}
