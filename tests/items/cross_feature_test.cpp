#include "../../native/items/loot.hpp"
#include "../../native/items/market.hpp"
#include <cassert>
#include <iostream>
using namespace mmo::items;
static Request item_req(const Ledger&l,OwnerId owner,Action a,ItemId item,int from,int to,int qty=1){
    return {a,item,from,to,qty,l.next_serial(owner),l.inventory(owner)->revision};
}
static MarketRequest market_req(const Market&m,const Ledger&l,OwnerId owner,MarketAction a,ListingId listing=0,ItemId item=0,int qty=0,int price=0,uint64_t ttl=0){
    auto*v=m.listing(listing);return {a,listing,item,qty,price,m.next_serial(owner),l.inventory(owner)->revision,v?v->revision:0,ttl};
}
int main(){
    OwnerId hero=profile(0),inactive=profile(4),npc1=npc(7),npc2=npc(8);
    Ledger items;for(auto owner:{hero,inactive,npc1,npc2})assert(items.create_owner(owner,0));
    int hero_gold=10,npc1_gold=100,npc2_gold=100,inactive_gold=10;
    LootAuthority loot(52);Market market;
    DeathInput death;death.killer=hero;death.level=1;death.tick=1;death.x_centi=1000;death.y_centi=1000;
    for(uint32_t n=1;n<10000;++n){
        death.key={n,1};death.event_id=n;auto result=loot.resolve(death);assert(result);
        if(result.has_drop&&definition(loot.drop(death.key)->spec.definition)->slot!=EquipSlot::none)break;
    }
    auto claim=loot.claim(items,hero,death.key,1,1000,1000,0);assert(claim);auto id=claim.item;
    auto slot=items.item(id)->slot;
    auto r=item_req(items,hero,Action::bank_deposit,id,slot,0);
    assert(items.request(hero,0,1,r,false,false,true));
    assert(items.request(hero,0,1,r,false,false,true).replay);
    assert(loot.resolve(death).replay&&loot.claim(items,hero,death.key,1,1000,1000,0).replay);
    assert(items.item(id)->location==Location::bank&&items.inventory(hero)->bank[0]==id);
    MarketAccess at_market{4,true};
    assert(market.request(items,hero,market_req(market,items,hero,MarketAction::list,0,id,1,7,100),at_market,2).code==MarketCode::forbidden);
    assert(items.request(hero,0,1,item_req(items,hero,Action::bank_withdraw,id,0,slot),false,false,true));
    auto listing=market.request(items,hero,market_req(market,items,hero,MarketAction::list,0,id,1,7,100),at_market,2);
    assert(listing&&listing.item==id&&items.item(id)->location==Location::escrow);
    assert(!items.request(hero,0,1,item_req(items,hero,Action::bank_deposit,id,slot,0),false,false,true));
    assert(!items.transfer(hero,npc1,id,1));
    auto is=encode(items),ls=encode_loot(loot),ms=encode_market(market,items);
    Ledger resumed;LootAuthority loot2(52);Market resumed_market;
    assert(decode(is,resumed)&&decode_loot(ls,loot2)&&decode_market(ms,resumed_market,resumed));
    assert(!decode_market("",resumed_market,resumed));assert(encode_market(resumed_market,resumed)==ms);
    auto old_buy=market_req(resumed_market,resumed,npc1,MarketAction::buy,listing.listing,id,1,7);
    auto sold=resumed_market.request(resumed,npc1,old_buy,at_market,3,{npc1,&npc1_gold},{hero,&hero_gold});
    assert(sold&&sold.item==id&&hero_gold==17&&npc1_gold==93&&resumed.item(id)->owner==npc1);
    assert(resumed_market.request(resumed,npc1,old_buy,at_market,4,{npc1,&npc1_gold},{hero,&hero_gold}).replay);
    assert(loot2.claim(resumed,hero,death.key,4,1000,1000,0).replay&&resumed.item(id)->owner==npc1);
    assert(!resumed.request(hero,0,1,item_req(resumed,hero,Action::bank_withdraw,id,0,slot),false,false,true));
    assert(!resumed.request(inactive,0,1,item_req(resumed,inactive,Action::bank_deposit,id,slot,0),false,false,true));
    // Stress one *actual* unique gear instance through thousands of market
    // transfers and personal bank moves, never minting a second instance.
    OwnerId owner=npc1;int* purse=&npc1_gold;int* other_purse=&npc2_gold;
    for(int i=0;i<5000;++i){
        OwnerId other=owner==npc1?npc2:npc1;
        const int from=resumed.item(id)->slot;
        assert(resumed.request(owner,0,1,item_req(resumed,owner,Action::bank_deposit,id,from,0),false,false,true));
        assert(resumed.request(owner,0,1,item_req(resumed,owner,Action::bank_withdraw,id,0,from),false,false,true));
        auto lot=resumed_market.request(resumed,owner,market_req(resumed_market,resumed,owner,MarketAction::list,0,id,1,1,10),at_market,10+i);
        assert(lot&&lot.item==id);
        auto purchase=market_req(resumed_market,resumed,other,MarketAction::buy,lot.listing,id,1,1);
        assert(resumed_market.request(resumed,other,purchase,at_market,10+i,{other,other_purse},{owner,purse}));
        assert(resumed_market.request(resumed,other,purchase,at_market,10+i,{other,other_purse},{owner,purse}).replay);
        assert(resumed.item(id)->owner==other&&resumed.item(id)->location==Location::bag);
        assert(hero_gold+npc1_gold+npc2_gold+inactive_gold==220);
        owner=other;std::swap(purse,other_purse);
        if(i%100==0)assert(resumed_market.valid(resumed));
    }
    assert(resumed_market.valid(resumed)&&resumed.items().size()==9); // eight bound starter pieces + one actual drop
    Ledger final;Market final_market;LootAuthority final_loot(52);
    assert(decode(encode(resumed),final)&&decode_market(encode_market(resumed_market,resumed),final_market,final)&&decode_loot(encode_loot(loot2),final_loot));
    assert(final_loot.claim(final,hero,death.key,1,1000,1000,0).replay&&final.item(id)->owner==owner&&final.items().size()==9);
    std::cout<<"loot -> bank -> market escrow -> NPC -> 5000 trades/10000 bank operations + replay/reload: one identical item, 220 conserved gold: PASS\n";
}
