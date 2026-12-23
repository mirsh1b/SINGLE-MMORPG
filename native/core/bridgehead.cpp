#include "terrain.hpp"
#include <array>
namespace mmo {
void Terrain::bridgehead(){
    // Small bridge forts are landmarks, not a town in miniature. Their real
    // foundations stay outside the uninterrupted east-west carriageway.
    auto building=[&](int x,int y,int w,int h,int style){
        for(int j=0;j<h;j++)for(int i=0;i<w;i++){
            const auto v=fine(x+i,y+j);
            if(v==Tile::water||v==Tile::bridge||v==Tile::house)return;
        }
        for(int j=0;j<h;j++)for(int i=0;i<w;i++){
            const int k=(y+j)*FW+x+i;
            auto surface=fine_[k];if(surface==uint8_t(Tile::boulder)||surface==uint8_t(Tile::pine))surface=uint8_t(Tile::grass);
            under_.push_back({k,surface});fine_put(x+i,y+j,Tile::house);
        }
        buildings_.push_back({x,y,w,h,style});
    };
    building(1136,765,6,4,0);building(1178,765,6,4,1);
    building(1141,769,1,1,12);building(1179,769,1,1,13);
    building(1146,768,1,1,8);building(1176,768,1,1,8);
    building(1136,779,3,2,5);building(1182,779,3,2,4);
    building(1139,779,2,1,14);building(1135,778,1,1,9);
    building(1181,778,1,1,9);building(1184,778,2,1,10);
    for(auto offset:std::array<std::pair<int,int>,24>{{{1133,765},{1132,764},{1130,766},{1134,762},
        {1136,760},{1140,760},{1144,763},{1147,762},{1145,780},{1146,782},{1143,782},{1140,784},
        {1137,783},{1131,782},{1132,780},{1184,763},{1180,761},{1179,762},{1185,761},{1187,763},
        {1189,779},{1187,781},{1184,783},{1185,784}}}){
        auto [x,y]=offset;const auto before=fine(x,y);
        if((before==Tile::grass||before==Tile::dirt||before==Tile::forest)&&x%8!=4&&y%8!=4)fine_put(x,y,Tile::pine);
    }
}
}
