#include "../../native/economy/npc_trade.hpp"
#include <cassert>
#include <iostream>
using namespace mmo;
using namespace mmo::items;
using namespace mmo::economy;
int main(){
    Ledger bag;Market market;OwnerId seller=npc(4),buyer=npc(6),other=npc(7);
    assert(bag.create_owner(seller,0)&&bag.create_owner(buyer,0)&&bag.create_owner(other,1));
    auto hide=bag.grant(buyer,def_id(Family::hide,1),Quality::common,3);
    auto food=bag.grant(buyer,def_id(Family::food,1),Quality::common,2);
    auto wrong=bag.grant(buyer,def_id(Family::bow,1),Quality::rare,1,{{{AffixKind::damage,1},{}}});
    auto sword=bag.grant(seller,def_id(Family::sword,1),Quality::fine,1,
                         {{{AffixKind::damage,2},{}}});
    assert(hide&&food&&wrong&&sword);
    auto*inv=bag.inventory(seller);
    MarketRequest req;req.action=MarketAction::list;req.item=sword;req.qty=1;req.unit_price=8;req.serial=market.next_serial(seller);
    req.inventory_revision=inv->revision;req.ttl=3600;
    int cash=100;auto list=market.request(bag,seller,req,{1004,true},1,{seller,&cash},{seller,&cash});
    assert(list);
    auto before=encode(bag),orders=encode_market(market,bag);
    auto p=choose_trade(bag,market,buyer,0,1,30,40,120,25,60,5);
    assert(p.consume_food&&!p.wants_food&&p.sell_item==hide&&p.sell_qty==3&&p.unit_price==1);
    assert(p.buy_listing==list.listing&&!p.equip_item);
    assert(encode(bag)==before&&encode_market(market,bag)==orders);
    auto q=choose_trade(bag,market,other,1,1,10,40,90,20,85,5);
    assert(q.wants_food&&!q.consume_food&&!q.buy_listing);
    auto upgrade=bag.grant(buyer,def_id(Family::sword,1),Quality::rare,1,
                           {{{AffixKind::damage,2},{}}});assert(upgrade);
    auto z=choose_trade(bag,market,buyer,0,1,30,110,120,60,60,5);
    assert(z.equip_item==upgrade&&z.sell_item!=upgrade&&!z.buy_listing);
    auto poor=choose_trade(bag,market,other,1,1,1,10,90,10,85,5);
    assert(!poor.wants_food&&!poor.buy_listing);
    std::cout<<"NPC TRADE PASS: real nonbound loot, compatible strict upgrades, physical market listing, food need; no mutation/duplicate authority\n";
}
