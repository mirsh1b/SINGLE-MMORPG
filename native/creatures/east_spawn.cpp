#include "authoring.hpp"

namespace mmo::creatures {
void spawn_east(CampWriter& w) {
    w.species(0,"dune_scorpion","Песчаный скорпион");
    w.species(1,"caravan_raider","Пустынный разбойник");
    w.species(2,"basalt_sentinel","Базальтовый страж");
    w.species(3,"cursed_revenant","Проклятый рыцарь");
    // Authored centres in macro coords; CampWriter validates actual floor and
    // selects stable individual home cells outside roads, towns and obstacles.
    // These are a first sparse ecology pass, not balanced encounters.
    auto camp=[&](int mx,int my,int species,int low,int high,int count,int radius) {
        w.camp(mx*8+4,my*8+4,species,low,high,count,radius,0);
    };
    // Пески: loose natural groups away from main caravan road.
    camp(224,149,0,25,29,3,5);
    camp(240,128,0,29,34,2,5);
    camp(254,120,0,33,38,3,5);
    // Caravan raiders keep to side tracks and approaches, not market squares.
    camp(202,143,1,25,30,2,5);
    camp(229,126,1,31,35,3,5);
    camp(244,143,1,35,40,2,4);
    // Ash island: widely spaced elite basalt constructs.
    camp(228,56,2,60,65,2,4);
    camp(247,43,2,68,73,2,4);
    camp(233,34,2,74,80,2,5);
    // Cursed frontiers: all three sites are actual frontier, not desert;
    // zone centre (216,97) itself lies across the actual desert boundary.
    camp(208,97,3,80,87,2,4);
    camp(210,93,3,87,94,2,4);
    camp(203,103,3,94,100,2,4);
}
}
