#include "market.hpp"
#include <charconv>
#include <limits>
#include <locale>
#include <sstream>
#include <type_traits>
namespace mmo::items {
namespace {
constexpr uint64_t max_counter=uint64_t(std::numeric_limits<int64_t>::max())-1;
class Reader {
    std::istringstream in;
public:
    explicit Reader(std::string_view s):in(std::string(s)){in.imbue(std::locale::classic());}
    bool word(std::string_view expected){std::string s;return bool(in>>s)&&s==expected;}
    template<class T>bool number(T&out){
        static_assert(std::is_integral<T>::value);
        std::string s;if(!(in>>s)||s.empty()||s.size()>24)return false;
        T v{};const auto r=std::from_chars(s.data(),s.data()+s.size(),v);
        if(r.ec!=std::errc{}||r.ptr!=s.data()+s.size())return false;
        out=v;return true;
    }
    bool done(){in>>std::ws;return in.eof();}
};
}
std::string encode_market(const Market&m,const Ledger&items){
    if(!m.valid(items))return {};
    std::ostringstream s;s.imbue(std::locale::classic());
    s<<"SINGLE_MARKET 1\nNEXT "<<m.next_<<"\nLISTINGS "<<m.listings_.size()<<'\n';
    for(const auto&[id,v]:m.listings_)
        s<<id<<' '<<v.seller<<' '<<v.original_item<<' '<<v.market<<' '<<v.unit_price<<' '<<v.original_qty<<' '
         <<v.remaining<<' '<<v.posted<<' '<<v.expires<<' '<<v.revision<<' '<<int(v.state)<<'\n';
    s<<"RECEIPTS "<<m.last_.size()<<'\n';
    for(const auto&[owner,entry]:m.last_){
        auto&r=entry.request;auto&v=entry.result;
        s<<owner<<' '<<int(r.action)<<' '<<r.listing<<' '<<r.item<<' '<<r.qty<<' '<<r.unit_price<<' '
         <<r.serial<<' '<<r.inventory_revision<<' '<<r.listing_revision<<' '<<r.ttl<<' '
         <<int(v.code)<<' '<<v.listing<<' '<<v.item<<' '<<v.revision<<'\n';
    }
    return s.str()+"END\n";
}
bool decode_market(std::string_view blob,Market&live,const Ledger&items){
    if(blob.empty()){if(!items.escrows().empty())return false;live=Market{};return true;}
    if(blob.size()>32*1024*1024)return false;
    Reader r(blob);Market next;int version=0;size_t n=0;
    if(!r.word("SINGLE_MARKET")||!r.number(version)||version!=1||
       !r.word("NEXT")||!r.number(next.next_)||!next.next_||next.next_>max_counter+1||
       !r.word("LISTINGS")||!r.number(n)||n>100000)return false;
    for(size_t i=0;i<n;++i){
        Listing v;int state=0;
        if(!r.number(v.id)||!r.number(v.seller)||!r.number(v.original_item)||!r.number(v.market)||
           !r.number(v.unit_price)||!r.number(v.original_qty)||!r.number(v.remaining)||!r.number(v.posted)||
           !r.number(v.expires)||!r.number(v.revision)||!r.number(state)||state<0||state>int(ListingState::claimed))return false;
        v.state=ListingState(state);if(!next.listings_.emplace(v.id,v).second)return false;
    }
    if(!r.word("RECEIPTS")||!r.number(n)||n>2004)return false;
    for(size_t i=0;i<n;++i){
        OwnerId owner=0;Market::Receipt receipt;auto&in=receipt.request;auto&out=receipt.result;
        int action=0,code=0;
        if(!r.number(owner)||!r.number(action)||action<0||action>int(MarketAction::claim)||
           !r.number(in.listing)||!r.number(in.item)||!r.number(in.qty)||!r.number(in.unit_price)||!r.number(in.serial)||
           !r.number(in.inventory_revision)||!r.number(in.listing_revision)||!r.number(in.ttl)||
           !r.number(code)||code<0||code>int(MarketCode::price_changed)||!r.number(out.listing)||!r.number(out.item)||!r.number(out.revision))return false;
        in.action=MarketAction(action);out.code=MarketCode(code);
        auto*inv=items.inventory(owner);
        if(!inv||in.inventory_revision>inv->revision||out.revision>inv->revision||!next.last_.emplace(owner,receipt).second)return false;
    }
    if(!r.word("END")||!r.done()||!next.valid(items))return false;
    live=std::move(next);return true;
}
}
