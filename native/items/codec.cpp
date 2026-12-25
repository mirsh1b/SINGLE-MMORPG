#include "ledger.hpp"
#include <charconv>
#include <limits>
#include <locale>
#include <sstream>
#include <type_traits>
namespace mmo::items {
namespace {
constexpr uint64_t max_counter=uint64_t(std::numeric_limits<int64_t>::max())-1;
constexpr size_t max_owners=2004,max_records=max_owners*(bag_size+equip_size+bank_size+20);
constexpr size_t max_bytes=16*1024*1024;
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
std::string encode(const Ledger&l){
    if(!l.valid())return {};
    std::ostringstream s;s.imbue(std::locale::classic());
    s<<"SINGLE_ITEMS 3\nNEXT "<<l.next_id_<<"\nOWNERS "<<l.owners_.size()<<'\n';
    for(const auto&[owner,inv]:l.owners_){
        const auto&r=inv.last;
        s<<owner<<' '<<inv.job<<' '<<inv.revision<<' '<<r.serial<<' '<<r.expected_revision<<' '<<int(r.action)<<' '
         <<r.item<<' '<<r.from<<' '<<r.to<<' '<<r.qty<<' '<<int(inv.last_code)<<' '<<int(inv.last_consumed)<<'\n';
    }
    s<<"ITEMS "<<l.items_.size()<<'\n';
    for(const auto&[id,v]:l.items_){
        s<<id<<' '<<v.definition<<' '<<int(v.quality)<<' '<<v.qty<<' '<<int(v.starter)<<' '
         <<v.owner<<' '<<int(v.location)<<' '<<v.slot;
        for(auto a:v.affixes)s<<' '<<int(a.kind)<<' '<<a.amount;
        s<<' '<<v.escrow_listing<<'\n';
    }
    s<<"END\n";return s.str();
}
bool decode(std::string_view blob,Ledger&live){
    if(blob.empty()){live=Ledger{};return true;} // legacy caller initializes owners and migrates real counters
    if(blob.size()>max_bytes)return false;
    Reader r(blob);Ledger next;int version=0;size_t n=0;
    if(!r.word("SINGLE_ITEMS")||!r.number(version)||(version!=1&&version!=2&&version!=3)||
       !r.word("NEXT")||!r.number(next.next_id_)||!next.next_id_||next.next_id_>max_counter+1||
       !r.word("OWNERS")||!r.number(n)||n>max_owners)return false;
    for(size_t i=0;i<n;++i){
        OwnerId owner=0;Inventory inv;int action=0,code=0,family=0;
        auto&last=inv.last;
        if(!r.number(owner)||!r.number(inv.job)||!r.number(inv.revision)||
           !r.number(last.serial)||!r.number(last.expected_revision)||!r.number(action)||
           !r.number(last.item)||!r.number(last.from)||!r.number(last.to)||!r.number(last.qty)||
           !r.number(code)||!r.number(family))return false;
        if(!valid_owner(owner)||inv.job<0||inv.job>3||!inv.revision||inv.revision>max_counter||
           last.serial>max_counter||last.expected_revision>inv.revision||action<0||action>(version<3?int(Action::use):int(Action::bank_withdraw))||
           code<0||code>int(Code::overflow)||family<1||family>18)return false;
        last.action=Action(action);inv.last_code=Code(code);inv.last_consumed=Family(family);
        if(!last.serial&&(last.expected_revision||last.action!=Action::move||last.item||
            last.from!=-1||last.to!=-1||last.qty!=1||inv.last_code!=Code::unavailable||inv.last_consumed!=Family::sword))return false;
        if(!next.owners_.emplace(owner,inv).second)return false;
    }
    if(!r.word("ITEMS")||!r.number(n)||n>max_records||n>next.owners_.size()*(bag_size+equip_size+bank_size+20))return false;
    for(size_t i=0;i<n;++i){
        Item v;int q=0,starter=0,location=0;
        if(!r.number(v.id)||!r.number(v.definition)||!r.number(q)||!r.number(v.qty)||!r.number(starter)||
           !r.number(v.owner)||!r.number(location)||!r.number(v.slot))return false;
        if(!v.id||v.id>=next.next_id_||q<0||q>3||(starter!=0&&starter!=1)||
           location<0||location>(version==1?int(Location::equipped):(version==2?int(Location::escrow):int(Location::bank))))return false;
        v.quality=Quality(q);v.starter=starter!=0;v.location=Location(location);
        for(auto&a:v.affixes){
            int kind=0;
            if(!r.number(kind)||kind<0||kind>int(AffixKind::speed_bp)||!r.number(a.amount))return false;
            a.kind=AffixKind(kind);
        }
        if(version>=2&&!r.number(v.escrow_listing))return false;
        auto it=next.owners_.find(v.owner);
        if(it==next.owners_.end()||!valid_item(v))return false;
        auto&inv=it->second;
        if(v.location==Location::bag){
            if(v.slot<0||v.slot>=int(bag_size)||inv.bag[size_t(v.slot)])return false;
        }else if(v.location==Location::equipped){
            if(v.slot<0||v.slot>=int(equip_size)||inv.equipped[size_t(v.slot)])return false;
        }else if(v.location==Location::bank){
            if(v.slot<0||v.slot>=int(bank_size)||inv.bank[size_t(v.slot)])return false;
        }else if(v.slot!=-1||!v.escrow_listing||v.starter||next.escrow_.count(v.escrow_listing))return false;
        if(v.location!=Location::escrow&&v.escrow_listing)return false;
        if(!next.items_.emplace(v.id,v).second)return false;
        if(v.location==Location::escrow)next.escrow_.emplace(v.escrow_listing,v.id);
        else next.place(v.id,v.owner,v.location,v.slot);
    }
    if(!r.word("END")||!r.done()||!next.valid())return false;
    live=std::move(next);return true;
}
}
