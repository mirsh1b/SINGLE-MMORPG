#pragma once
#include "terrain.hpp"
#include <unordered_map>

namespace mmo {
struct Actor;

// Derived afresh from living overworld participants before anyone moves.
// No camera dependence, reservations or steering timers to serialize.
class FootTraffic {
    struct Walker {uint32_t id;Vec pos,velocity;int next;};
    std::unordered_map<int,int> heads_;
    std::unordered_map<int,int> destinations_;
    std::vector<Walker> walkers_;
    double avoidance(const Actor&,Vec forward)const;
public:
    void clear();
    void add(const Actor&);
    int incoming(int site)const;
    Vec steer(const Terrain&,Actor&,double stride)const;
};
Vec site_approach(const Terrain&,Vec center,uint32_t key);
}
