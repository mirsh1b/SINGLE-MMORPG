#include "ledger.hpp"
#include "../core/world.hpp"
#include <charconv>
#include <locale>
#include <sstream>
#include <type_traits>
namespace mmo::services {
namespace {
template<class T>bool number(std::istream&in,T&out){
    static_assert(std::is_integral<T>::value);
    std::string token;if(!(in>>token)||token.size()>24||token.empty())return false;
    T v{};const auto r=std::from_chars(token.data(),token.data()+token.size(),v);
    if(r.ec!=std::errc{}||r.ptr!=token.data()+token.size())return false;
    out=v;return true;
}
bool parse(std::string_view blob,Account&v){
    if(blob.empty())return true; // new slot
    if(blob.size()>512)return false;
    std::istringstream in{std::string(blob)};in.imbue(std::locale::classic());
    std::string marker,end;int version=0,action=0,code=0;
    if(!(in>>marker)||marker!="SINGLE_PROFILE"||!number(in,version)||version!=1||
       !number(in,v.bank)||!number(in,v.food)||!number(in,v.last.serial)||
       !number(in,action)||!number(in,v.last.station)||!number(in,v.last.amount)||
       !number(in,code)||!(in>>end)||end!="END")return false;
    in>>std::ws;if(!in.eof())return false;
    if(v.bank<0||v.food<0||action<0||action>int(Action::consume_food)||
       code<0||code>int(Code::invalid_actor))return false;
    v.last.action=Action(action);v.last_code=Code(code);
    if(!v.last.serial&&(v.last.station||v.last.amount||v.last.action!=Action::buy_food||v.last_code!=Code::unavailable))return false;
    return true;
}
}
std::string Ledger::export_profile(uint32_t actor_id)const{
    if(actor_id!=1)return {};
    const auto v=account(actor_id);
    std::ostringstream s;s.imbue(std::locale::classic());
    s<<"SINGLE_PROFILE 1\n"<<v.bank<<' '<<v.food<<' '<<v.last.serial<<' '
      <<int(v.last.action)<<' '<<v.last.station<<' '<<v.last.amount<<' '<<int(v.last_code)<<"\nEND\n";
    return s.str();
}
bool Ledger::import_profile(Actor&a,std::string_view blob){
    if(a.id!=1)return false;
    Account next;
    if(!parse(blob,next))return false;
    // The slot cannot transfer a physical seat or modify a station's stock.
    // Allocate before releasing any previous occupant.
    auto&previous=accounts_[a.id];
    release(previous);previous=next;return true;
}
}
