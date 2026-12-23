#include "authoring.hpp"

namespace mmo::creatures {
void spawn_west(CampWriter& w) {
    w.species(0,"west.grey_wolf","Серый волк");
    w.species(1,"west.wild_boar","Дикий кабан");
    w.species(2,"west.forest_outlaw","Лесной разбойник");
    w.species(3,"west.frost_troll","Ледяной тролль");

    // Macro landmarks are only inputs for authoring. Each camp center is a
    // real fine coordinate selected near its corresponding wilderness zone.
    // These are placement / level bands, not combat or economy parameters.
    constexpr int S=8;
    auto camp=[&](int mx,int my,int species,int low,int high,int count,int radius) {
        w.camp(mx*S+4,my*S+4,species,low,high,count,radius,0);
    };
    camp(96,90,0,1,3,3,5);
    camp(70,86,0,3,6,3,6);
    camp(45,76,0,6,8,2,6);
    camp(113,100,1,2,4,2,5);
    camp(54,75,1,4,7,3,7);
    camp(124,93,1,7,10,3,5);
    camp(75,113,2,10,15,3,6);
    camp(96,119,2,15,20,3,7);
    camp(84,66,2,20,25,2,6);
    camp(96,31,3,40,46,2,6);
    camp(113,28,3,46,52,2,7);
    camp(146,25,3,52,60,2,7);
}
}
