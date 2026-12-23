#pragma once
#include <cstdint>
#include <vector>
#include <map>
#include <deque>
#include <mutex>
namespace mmo {
// The terrain is currently static after authoring. This is a cache of the
// *same* physical sector graph, not a second approximate navigation model.
struct MacroNav {
    std::vector<uint8_t> exits;
    std::vector<int> component;
    mutable std::mutex lock;
    mutable std::map<uint64_t,std::vector<uint32_t>> memo;
    mutable std::deque<uint64_t> fifo;
    mutable size_t memo_nodes=0;
    bool lookup(uint64_t,std::vector<uint32_t>&)const;
    void remember(uint64_t,const std::vector<uint32_t>&)const;
};
}
