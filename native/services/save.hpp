#pragma once
#include "ledger.hpp"
namespace mmo::services {
// A v1 service checkpoint, not a whole-world save. Reads/writes actor purses,
// HP/energy, service inventory/bank, finite stock, and last command receipts.
// Station layout/price/staff are current authoritative definitions. A blank
// legacy payload leaves the freshly initialized ledger/actors unchanged.
std::string encode(const Ledger&,const std::vector<Actor>&,uint64_t tick);
// Transactional: on malformed/unknown version or IDs, no actor/ledger mutation.
// World rest is recovered only for a valid current seat, never via wall clock.
bool decode(std::string_view,Ledger&,std::vector<Actor>&,uint64_t current_tick);
}
