#pragma once
#include "../items/market.hpp"
#include <functional>
#include <map>
#include <vector>
namespace mmo {
using MarketWalletResolver=std::function<int*(items::OwnerId)>;
enum class EconomyGoal:uint8_t {none,market,tavern};
struct EconomyTrip {EconomyGoal goal=EconomyGoal::none;uint64_t retry=0;items::ItemId preferred_sale=0;};
struct ResourceState {int stock=0;uint64_t regen_tick=0;};
}
