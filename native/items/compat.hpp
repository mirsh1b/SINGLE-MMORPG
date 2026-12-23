#pragma once
#include "ledger.hpp"
#include "../services/ledger.hpp"
namespace mmo {
struct Actor;
namespace items {
// Single-thread bridge. No duplicate legacy counters after successful import;
 // never lose old quantities if there is not enough bag capacity.
bool migrate_legacy(Ledger&,services::Ledger&,Actor&,OwnerId);
int count_family(const Ledger&,OwnerId,Family);
services::Result buy_food(Ledger&,services::Ledger&,Actor& customer,Actor* staff,
                          OwnerId,const services::Request&,uint64_t tick);
}
}
