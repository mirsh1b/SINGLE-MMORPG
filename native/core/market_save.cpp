#include "world.hpp"
#include <charconv>
#include <limits>
#include <locale>
#include <sstream>
#include <type_traits>
namespace mmo {
namespace {
constexpr int capacity=120;
constexpr uint64_t max_tick=UINT64_MAX-1000000;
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
    bool payload(size_t n,std::string&out){
        if(in.get()!='\n')return false;
        out.resize(n);if(n&&!in.read(out.data(),std::streamsize(n)))return false;
        return in.peek()==std::char_traits<char>::eof();
    }
};
bool resource_site(const Terrain& t,size_t i){return t.landmarks()[i].kind!=SiteKind::town&&t.landmarks()[i].kind!=SiteKind::inn;}
}
std::string World::market_checkpoint()const{
    const auto market=items::encode_market(market_,gear_);if(market.empty())return {};
    std::ostringstream s;s.imbue(std::locale::classic());
    s<<"SINGLE_ECONOMY 2\nMERCHANT "<<merchant_next_<<"\nNODES "<<resources_.size()<<'\n';
    for(size_t i=0;i<resources_.size();++i)s<<i<<' '<<resources_[i].stock<<' '<<resources_[i].regen_tick<<'\n';
    s<<"TRIPS "<<economy_trips_.size()<<'\n';
    for(const auto&[actor,trip]:economy_trips_)s<<actor<<' '<<int(trip.goal)<<' '<<trip.retry<<' '<<trip.preferred_sale<<'\n';
    s<<"MARKET_BYTES "<<market.size()<<'\n'<<market;
    return s.str();
}
bool World::restore_market(std::string_view blob){
    items::Market next;std::vector<ResourceState> nodes;std::map<uint32_t,EconomyTrip> trips;
    if(blob.empty()){
        // Previous worlds had no real authorized market and no typed node stock.
        // Preserve their current Actor purses and item state, seed only nodes.
        if(!items::decode_market("",next,gear_))return false;
        for(size_t i=0;i<terrain_.landmarks().size();++i)nodes.push_back({resource_site(terrain_,i)?capacity:0,time_});
        market_=std::move(next);resources_=std::move(nodes);economy_trips_.clear();merchant_next_=time_;return true;
    }
    if(blob.size()>36*1024*1024)return false;
    Reader r(blob);size_t n=0;uint64_t next_merchant=0;int version=0;
    if(!r.word("SINGLE_ECONOMY")||!r.number(version)||(version!=1&&version!=2)||
       !r.word("MERCHANT")||!r.number(next_merchant)||next_merchant>max_tick||next_merchant>time_+10||
       !r.word("NODES")||!r.number(n)||
       (n!=terrain_.landmarks().size()&&!(upgrading_legacy_layout()&&n==sites(false).size())))return false;
    for(size_t i=0;i<n;++i){
        size_t id=0;ResourceState node;
        if(!r.number(id)||id!=i||!r.number(node.stock)||node.stock<0||node.stock>(resource_site(terrain_,i)?capacity:0)||
           !r.number(node.regen_tick)||node.regen_tick>time_)return false;
        nodes.push_back(node);
    }
    while(nodes.size()<terrain_.landmarks().size()){
        size_t i=nodes.size();nodes.push_back({resource_site(terrain_,i)?capacity:0,time_});
    }
    if(!r.word("TRIPS")||!r.number(n)||n>people_.size())return false;
    for(size_t i=0;i<n;++i){
        uint32_t id=0;int goal=0;EconomyTrip trip;
        if(!r.number(id)||id<=4||id>people_.size()||(upgrading_legacy_layout()&&id>legacy_npcs()+1)||people_[id-1].id!=id||
           !r.number(goal)||goal<0||goal>int(EconomyGoal::tavern)||!r.number(trip.retry)||trip.retry>max_tick||trip.retry>time_+300)return false;
        trip.goal=EconomyGoal(goal);
        if(version==2&&(!r.number(trip.preferred_sale)||trip.preferred_sale>uint64_t(INT64_MAX)-1||(trip.goal!=EconomyGoal::market&&trip.preferred_sale)))return false;
        if(!trips.emplace(id,trip).second)return false;
    }
    std::string payload;
    if(!r.word("MARKET_BYTES")||!r.number(n)||n>32*1024*1024||!r.payload(n,payload)||
       !items::decode_market(payload,next,gear_))return false;
    market_=std::move(next);resources_=std::move(nodes);economy_trips_=std::move(trips);merchant_next_=next_merchant;return true;
}
}
