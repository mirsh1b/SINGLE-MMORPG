#include "../../native/items/market.hpp"
#include <cassert>
#include <iostream>
using namespace mmo::items;
static MarketRequest req(const Market&m,const Ledger&l,OwnerId owner,MarketAction a,ListingId listing=0,ItemId item=0,int qty=0,int price=0,uint64_t ttl=0){
    auto*v=m.listing(listing);return {a,listing,item,qty,price,m.next_serial(owner),l.inventory(owner)->revision,v?v->revision:0,ttl};
}
int main(){
    auto hero=profile(1),inactive=profile(2),npc1=npc(7),npc2=npc(8);
    Ledger l;assert(l.create_owner(hero,0)&&l.create_owner(inactive,1)&&l.create_owner(npc1,2)&&l.create_owner(npc2,0));
    int hero_gold=100,inactive_gold=5,npc1_gold=100,npc2_gold=40;
    Market m;MarketAccess access{5,true};
    auto ore=l.grant(npc1,def_id(Family::ore,1),Quality::common,10);
    auto r=req(m,l,npc1,MarketAction::list,0,ore,6,3,200);
    auto listed=m.request(l,npc1,r,access,1);assert(listed&&!listed.replay);
    auto listing=listed.listing,held=listed.item;
    assert(held!=ore&&l.item(ore)->qty==4&&l.escrow_item(listing)->qty==6&&l.item(held)->location==Location::escrow);
    assert(m.request(l,npc1,r,access,1).replay&&!l.transfer(npc1,hero,held,1));
    auto bogus=r;bogus.unit_price=1;assert(m.request(l,npc1,bogus,access,1).code==MarketCode::stale);
    r=req(m,l,hero,MarketAction::buy,listing,held,2,4);
    assert(m.request(l,hero,r,access,2,{hero,&hero_gold},{npc1,&npc1_gold}).code==MarketCode::price_changed);
    r=req(m,l,hero,MarketAction::buy,listing,held,2,3);
    auto purchased=m.request(l,hero,r,access,2,{hero,&hero_gold},{npc1,&npc1_gold});
    assert(purchased&&!purchased.replay&&hero_gold==94&&npc1_gold==106&&m.listing(listing)->remaining==4);
    assert(l.item(purchased.item)->owner==hero&&l.item(purchased.item)->qty==2&&l.escrow_item(listing)->qty==4);
    assert(m.request(l,hero,r,access,2,{hero,&hero_gold},{npc1,&npc1_gold}).replay&&hero_gold==94);
    // Real NPC buys remaining stock. A second buyer with stale listing revision loses.
    auto losing=req(m,l,npc2,MarketAction::buy,listing,held,4,3);
    auto win=req(m,l,hero,MarketAction::buy,listing,held,4,3);
    assert(m.request(l,hero,win,access,3,{hero,&hero_gold},{npc1,&npc1_gold}));
    assert(m.listing(listing)->state==ListingState::sold&&!l.escrow_item(listing)&&hero_gold==82&&npc1_gold==118);
    assert(!m.request(l,npc2,losing,access,3,{npc2,&npc2_gold},{npc1,&npc1_gold})&&npc2_gold==40);
    // Actual inactive profile wallet can receive sale proceeds without spawning it.
    auto bow=l.grant(inactive,def_id(Family::bow,1),Quality::fine,1);
    auto item=m.request(l,inactive,req(m,l,inactive,MarketAction::list,0,bow,1,25,200),access,4);
    assert(item&&item.item==bow);
    assert(m.request(l,npc2,req(m,l,npc2,MarketAction::buy,item.listing,bow,1,25),access,4,{npc2,&npc2_gold},{inactive,&inactive_gold}));
    assert(l.item(bow)->owner==npc2&&npc2_gold==15&&inactive_gold==30);
    // Seller cancellation with full bag keeps real item escrow until claim.
    auto shield=l.grant(npc1,def_id(Family::shield,1),Quality::common,1);
    auto pending=m.request(l,npc1,req(m,l,npc1,MarketAction::list,0,shield,1,12,100),access,5);
    while(l.grant(npc1,def_id(Family::wood,1),Quality::common,50)){}
    auto cancelled=m.request(l,npc1,req(m,l,npc1,MarketAction::cancel,pending.listing),access,5);
    assert(cancelled&&!cancelled.item&&m.listing(pending.listing)->state==ListingState::cancelled&&l.escrow_item(pending.listing)->id==shield);
    assert(m.request(l,npc1,req(m,l,npc1,MarketAction::claim,pending.listing),access,5).code==MarketCode::full);
    assert(m.valid(l));
    const auto item_save=encode(l),market_save=encode_market(m,l);Ledger restored;Market market;
    assert(!market_save.empty()&&decode(item_save,restored)&&decode_market(market_save,market,restored));
    assert(encode(restored)==item_save&&encode_market(market,restored)==market_save);
    assert(!decode_market("",market,restored));assert(encode_market(market,restored)==market_save);
    auto corrupt=market_save;corrupt.replace(corrupt.find("SINGLE_MARKET 1"),15,"SINGLE_MARKET 9");
    assert(!decode_market(corrupt,market,restored)&&encode_market(market,restored)==market_save);
    auto sell=restored.inventory(npc1)->bag.back();assert(restored.transfer(npc1,hero,sell,restored.item(sell)->qty));
    assert(market.request(restored,npc1,req(market,restored,npc1,MarketAction::claim,pending.listing),access,6));
    assert(restored.item(shield)->owner==npc1&&restored.item(shield)->location==Location::bag&&!restored.escrow_item(pending.listing));
    // Expiration leaves actual escrow; wrong access, insufficient purse, or self-buy denied.
    auto pair=restored.inventory(npc2)->bag[0];
    auto exp=market.request(restored,npc2,req(market,restored,npc2,MarketAction::list,0,pair,1,90,10),access,10);
    assert(exp);
    auto q=req(market,restored,hero,MarketAction::buy,exp.listing,pair,1,90);
    assert(market.request(restored,hero,q,access,11,{hero,&hero_gold},{npc2,&npc2_gold}).code==MarketCode::no_gold);
    assert(market.request(restored,hero,req(market,restored,hero,MarketAction::buy,exp.listing,pair,1,90),{6,true},11,{hero,&hero_gold},{npc2,&npc2_gold}).code==MarketCode::forbidden);
    market.expire(20);assert(market.listing(exp.listing)->state==ListingState::expired&&restored.escrow_item(exp.listing));
    assert(market.request(restored,npc2,req(market,restored,npc2,MarketAction::claim,exp.listing),access,20));
    assert(market.valid(restored)&&hero_gold+inactive_gold+npc1_gold+npc2_gold==245);
    std::cout<<"real market listing escrow, partial sale, competing buyers, inactive profile purse, full return/expiry, replay+save, currency conserved: PASS\n";
}
