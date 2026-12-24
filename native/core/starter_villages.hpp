#pragma once
#include "terrain.hpp"
#include <array>
namespace mmo {
struct StarterVillage {
    uint32_t id;Site site;
};
inline constexpr std::array<StarterVillage,6> starter_villages{{
    {1601,{"Берёзовый Лог",30,75,Region::green,SiteKind::town}},
    {1602,{"Светлый Дол",57,58,Region::green,SiteKind::town}},
    {1603,{"Медовые Луга",80,80,Region::green,SiteKind::town}},
    {1604,{"Кленовый Яр",119,79,Region::green,SiteKind::town}},
    {1605,{"Тихая Заводь",37,100,Region::green,SiteKind::town}},
    {1606,{"Вересковый Ключ",124,113,Region::green,SiteKind::town}}
}};
inline const StarterVillage* village_at(int macro_x,int macro_y){
    for(auto&v:starter_villages)if(v.site.x==macro_x&&v.site.y==macro_y)return &v;
    return nullptr;
}
inline uint32_t safe_village(Vec p){
    for(auto&v:starter_villages){auto c=local(v.site.x,v.site.y);
        if(p.x>=c.x-32&&p.x<=c.x+32&&p.y>=c.y-27&&p.y<=c.y+27)return v.id;}
    return 0;
}
std::vector<Vec> birthplaces(const Terrain&,unsigned count,uint32_t seed);
}
