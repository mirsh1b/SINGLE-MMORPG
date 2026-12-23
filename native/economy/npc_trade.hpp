#pragma once
#include "../items/market.hpp"
namespace mmo::economy {
struct TradePlan {
    items::ItemId sell_item=0;
    int sell_qty=0,unit_price=0;
    items::ListingId buy_listing=0;
    bool wants_food=false,consume_food=false;
    items::ItemId equip_item=0;
};
// Read-only decision: all IDs are from the live bag/equipment/escrow.
// World resolves actual staff/time/range, transactions and current revisions.
TradePlan choose_trade(const items::Ledger&,const items::Market&,items::OwnerId owner,
                       int job,int level,int gold,int hp,int maxHp,int energy,int maxEnergy,
                       int sellThreshold);
}
