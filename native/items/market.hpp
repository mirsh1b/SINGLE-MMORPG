#pragma once
#include "ledger.hpp"
namespace mmo::items {
using ListingId=uint64_t;
enum class ListingState:uint8_t {active,sold,cancelled,expired,claimed};
struct Listing {
    ListingId id=0;OwnerId seller=0;ItemId original_item=0;
    uint32_t market=0;int unit_price=0,original_qty=0,remaining=0;
    uint64_t posted=0,expires=0,revision=1;
    ListingState state=ListingState::active;
};
enum class MarketAction:uint8_t {list,buy,cancel,claim};
enum class MarketCode:uint8_t {ok,invalid,stale,unavailable,forbidden,full,no_gold,overflow,price_changed};
struct MarketRequest {
    MarketAction action=MarketAction::list;
    ListingId listing=0;ItemId item=0;
    int qty=0,unit_price=0;
    uint64_t serial=0,inventory_revision=0,listing_revision=0,ttl=0;
};
struct MarketResult {
    MarketCode code=MarketCode::invalid;
    bool replay=false;ListingId listing=0;ItemId item=0;uint64_t revision=0;
    explicit operator bool()const{return code==MarketCode::ok;}
};
struct MarketAccess {uint32_t market=0;bool allowed=false;};
struct WalletView {OwnerId owner=0;int* gold=nullptr;};
class Market {
public:
    const std::map<ListingId,Listing>& listings()const{return listings_;}
    const Listing* listing(ListingId)const;
    uint64_t next_serial(OwnerId)const;
    // Access and wallets are resolved by the authoritative World, never by UI.
    MarketResult request(Ledger&,OwnerId,const MarketRequest&,MarketAccess,uint64_t tick,
                         WalletView buyer={},WalletView seller={});
    void expire(uint64_t tick);
    bool valid(const Ledger&)const;
private:
    struct Receipt {MarketRequest request{};MarketResult result{};};
    ListingId next_=1;
    std::map<ListingId,Listing> listings_;
    std::map<OwnerId,Receipt> last_;
    MarketResult apply(Ledger&,OwnerId,const MarketRequest&,MarketAccess,uint64_t,WalletView,WalletView);
    friend std::string encode_market(const Market&,const Ledger&);
    friend bool decode_market(std::string_view,Market&,const Ledger&);
};
std::string encode_market(const Market&,const Ledger&);
bool decode_market(std::string_view,Market&,const Ledger&);
}
