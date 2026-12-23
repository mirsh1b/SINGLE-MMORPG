#include "market.hpp"
#include <limits>
#include <set>
namespace mmo::items {
namespace {
constexpr uint64_t max_counter=uint64_t(std::numeric_limits<int64_t>::max())-1,max_ttl=36000;
constexpr int max_price=1000000,max_qty=50;
constexpr size_t max_listings=100000;
bool same(const MarketRequest&a,const MarketRequest&b){
    return a.action==b.action&&a.listing==b.listing&&a.item==b.item&&a.qty==b.qty&&a.unit_price==b.unit_price&&
           a.serial==b.serial&&a.inventory_revision==b.inventory_revision&&a.listing_revision==b.listing_revision&&a.ttl==b.ttl;
}
bool pending(ListingState s){return s==ListingState::active||s==ListingState::cancelled||s==ListingState::expired;}
bool wallet(WalletView v,OwnerId owner){return v.owner==owner&&v.gold&&*v.gold>=0;}
}
const Listing* Market::listing(ListingId id)const{
    auto it=listings_.find(id);return it==listings_.end()?nullptr:&it->second;
}
uint64_t Market::next_serial(OwnerId owner)const{
    auto it=last_.find(owner);auto n=it==last_.end()?0:it->second.request.serial;
    return n>=max_counter?0:n+1;
}
void Market::expire(uint64_t tick){
    for(auto it=listings_.begin();it!=listings_.end();){
        auto&v=it->second;
        if(v.state==ListingState::active&&tick>=v.expires){v.state=ListingState::expired;++v.revision;}
        // Preserve unclaimed escrow indefinitely until rightful return. Old
        // closed history is bounded; sequential receipts still reject replay.
        if(!pending(v.state)&&tick>v.expires&&tick-v.expires>max_ttl)it=listings_.erase(it);
        else ++it;
    }
}
MarketResult Market::request(Ledger&ledger,OwnerId owner,const MarketRequest&r,MarketAccess access,uint64_t tick,
                            WalletView buyer,WalletView seller){
    const auto*inv=ledger.inventory(owner);
    if(!inv||int(r.action)>int(MarketAction::claim)||!r.serial)return {MarketCode::invalid};
    auto it=last_.find(owner);
    if(it!=last_.end()&&r.serial==it->second.request.serial){
        if(!same(r,it->second.request))return {MarketCode::stale};
        auto out=it->second.result;out.replay=true;out.revision=inv->revision;return out;
    }
    if(r.serial!=next_serial(owner)||r.inventory_revision!=inv->revision)return {MarketCode::stale,false,0,0,inv->revision};
    auto out=apply(ledger,owner,r,access,tick,buyer,seller);out.revision=ledger.inventory(owner)->revision;
    last_[owner]={r,out};return out;
}
MarketResult Market::apply(Ledger&ledger,OwnerId owner,const MarketRequest&r,MarketAccess access,uint64_t tick,
                          WalletView buyer,WalletView seller){
    if(!access.allowed||!access.market)return {MarketCode::forbidden};
    if(r.action==MarketAction::list){
        if(r.listing||r.listing_revision||!r.item||r.qty<1||r.qty>max_qty||
           r.unit_price<1||r.unit_price>max_price||r.ttl<10||r.ttl>max_ttl||tick>UINT64_MAX-r.ttl)return {MarketCode::invalid};
        if(next_>max_counter||listings_.size()>=max_listings)return {MarketCode::full};
        auto*v=ledger.item(r.item);
        if(!v||v->owner!=owner||v->location!=Location::bag||v->starter||r.qty>v->qty)return {MarketCode::forbidden};
        Listing x{next_,owner,0,access.market,r.unit_price,r.qty,r.qty,tick,tick+r.ttl,1,ListingState::active};
        auto it=listings_.emplace(x.id,x);
        if(!it.second)return {MarketCode::overflow};
        auto escrow=ledger.move_to_escrow(owner,r.item,r.qty,x.id);
        if(!escrow){listings_.erase(it.first);return {MarketCode::full};}
        it.first->second.original_item=escrow;++next_;
        return {MarketCode::ok,false,x.id,escrow};
    }
    auto it=listings_.find(r.listing);
    if(it==listings_.end())return {MarketCode::unavailable};
    auto&v=it->second;
    if(v.market!=access.market)return {MarketCode::forbidden};
    if(v.state==ListingState::active&&tick>=v.expires){v.state=ListingState::expired;++v.revision;}
    if(r.listing_revision!=v.revision)return {MarketCode::stale};
    auto*escrow=ledger.escrow_item(v.id);
    if(!pending(v.state)||!escrow||escrow->owner!=v.seller||escrow->qty!=v.remaining||escrow->id!=v.original_item)
        return {MarketCode::unavailable};
    if(r.action==MarketAction::buy){
        if(v.state!=ListingState::active||owner==v.seller||!wallet(buyer,owner)||!wallet(seller,v.seller)||buyer.gold==seller.gold)
            return {MarketCode::forbidden};
        if(r.item!=escrow->id||r.qty<1||r.qty>v.remaining)return {MarketCode::invalid};
        if(v.unit_price!=r.unit_price)return {MarketCode::price_changed};
        const int64_t cost=int64_t(r.qty)*v.unit_price;
        if(cost>std::numeric_limits<int>::max()||*seller.gold>std::numeric_limits<int>::max()-cost)return {MarketCode::overflow};
        if(*buyer.gold<cost)return {MarketCode::no_gold};
        auto id=ledger.take_escrow(v.id,owner,r.qty);
        if(!id)return {MarketCode::full};
        // transfer succeeded, both balances prechecked; no other writer in tick.
        *buyer.gold-=int(cost);*seller.gold+=int(cost);
        v.remaining-=r.qty;++v.revision;
        if(!v.remaining)v.state=ListingState::sold;
        return {MarketCode::ok,false,v.id,id};
    }
    if(owner!=v.seller)return {MarketCode::forbidden};
    if(r.action==MarketAction::cancel){
        if(v.state!=ListingState::active)return {MarketCode::unavailable};
        v.state=ListingState::cancelled;++v.revision;
        // A full bag must not make cancellation lose the seller's item.
        auto id=ledger.take_escrow(v.id,owner,v.remaining);
        if(id){v.remaining=0;v.state=ListingState::claimed;}
        return {MarketCode::ok,false,v.id,id};
    }
    if(r.action==MarketAction::claim){
        if(v.state!=ListingState::expired&&v.state!=ListingState::cancelled)return {MarketCode::unavailable};
        auto id=ledger.take_escrow(v.id,owner,v.remaining);
        if(!id)return {MarketCode::full};
        v.remaining=0;v.state=ListingState::claimed;++v.revision;
        return {MarketCode::ok,false,v.id,id};
    }
    return {MarketCode::invalid};
}
bool Market::valid(const Ledger&ledger)const{
    if(!next_||next_>max_counter+1||listings_.size()>max_listings||!ledger.valid())return false;
    std::set<ListingId> active;
    std::map<OwnerId,int> held;
    for(const auto&[id,v]:listings_){
        if(!id||id!=v.id||id>=next_||!ledger.inventory(v.seller)||!v.original_item||!v.market||
           v.unit_price<1||v.unit_price>max_price||v.original_qty<1||v.original_qty>max_qty||
           v.remaining<0||v.remaining>v.original_qty||!v.revision||v.revision>uint64_t(v.original_qty)+3||v.expires<=v.posted||
           v.expires-v.posted<10||v.expires-v.posted>max_ttl||int(v.state)>int(ListingState::claimed))return false;
        if(pending(v.state)){
            auto* escrow=ledger.escrow_item(id);
            if(!escrow||!v.remaining||escrow->owner!=v.seller||escrow->qty!=v.remaining||escrow->id!=v.original_item)return false;
            if(++held[v.seller]>20)return false;
            active.insert(id);
        }else if(v.remaining||ledger.escrow_item(id))return false;
    }
    if(active.size()!=ledger.escrows().size())return false;
    for(const auto&[id,item]:ledger.escrows())if(!active.count(id))return false;
    for(const auto&[owner,r]:last_){
        if(!ledger.inventory(owner)||!r.request.serial||r.request.serial>max_counter||
           int(r.request.action)>int(MarketAction::claim)||int(r.result.code)>int(MarketCode::price_changed)||r.result.replay)return false;
    }
    return true;
}
}
