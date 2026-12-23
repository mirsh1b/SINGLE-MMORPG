#include "world_adapter.hpp"
#include <charconv>
#include <cmath>
#include <iomanip>
#include <limits>
#include <locale>
#include <sstream>
namespace mmo::arena {
namespace {
constexpr uint64_t max_counter=std::numeric_limits<uint64_t>::max()-1000000;
template<class T>bool number(std::istream&in,T&v){
    std::string word;if(!(in>>word)||word.empty()||word.size()>32)return false;
    auto parsed=std::from_chars(word.data(),word.data()+word.size(),v);
    return parsed.ec==std::errc{}&&parsed.ptr==word.data()+word.size();
}
bool tag(std::istream&in,const char*expected){std::string name;return (in>>name)&&name==expected;}
bool valid_result(const Result&r,uint64_t now){
    if(r.tick>now||std::abs(int64_t(r.delta_a))>32||r.delta_b!=-r.delta_a)return false;
    if(r.outcome==Outcome::aborted)return r.reason>=FinishReason::timeout&&r.reason<=FinishReason::cancelled&&
        !r.death_a&&!r.death_b&&!r.delta_a;
    if(r.outcome==Outcome::a_win)return r.reason==FinishReason::death&&!r.death_a&&r.death_b;
    if(r.outcome==Outcome::b_win)return r.reason==FinishReason::death&&r.death_a&&!r.death_b;
    if(r.outcome==Outcome::draw)return r.reason==FinishReason::double_ko&&r.death_a&&r.death_b&&r.death_a!=r.death_b;
    return false;
}
}
std::string WorldAdapter::checkpoint()const{
    const auto queue=queue_.checkpoint();std::ostringstream s;s.imbue(std::locale::classic());
    s<<std::setprecision(std::numeric_limits<double>::max_digits10);
    s<<"SINGLE_ARENA_WORLD 2\nQUEUE "<<queue.size()<<'\n'<<queue<<'\n';
    s<<"BOOKINGS "<<bookings_.size()<<'\n';
    for(auto&[key,b]:bookings_)s<<"B "<<key<<' '<<int(b.waiting)<<' '<<b.goal.x<<' '<<b.goal.y<<' '<<b.retry<<'\n';
    s<<"RETRY "<<next_attempt_.size()<<'\n';
    for(auto&[key,t]:next_attempt_)s<<"T "<<key<<' '<<t<<'\n';
    s<<"RECENT "<<recent_.size()<<'\n';
    for(auto&[key,r]:recent_)s<<"R "<<key<<' '<<int(r.outcome)<<' '<<int(r.reason)<<' '<<r.tick<<' '
      <<r.death_a<<' '<<r.death_b<<' '<<r.delta_a<<' '<<r.delta_b<<'\n';
    s<<"END\n";return s.str();
}
bool WorldAdapter::restore(std::string_view blob,bool resume){
    // Migration from the original queue-only v1/v2: scheduling history did
    // not exist. Preserve every real rating, ticket, match and return.
    if(blob.rfind("SINGLE_ARENA ",0)==0){
        Queue staged;if(!staged.restore(blob,resume))return false;
        queue_=std::move(staged);bookings_.clear();next_attempt_.clear();recent_.clear();return true;
    }
    if(blob.empty()||blob.size()>2*1024*1024)return false;
    std::istringstream in{std::string(blob)};in.imbue(std::locale::classic());
    unsigned version=0;size_t count=0;WorldAdapter staged;
    if(!tag(in,"SINGLE_ARENA_WORLD")||!number(in,version)||version!=2||!tag(in,"QUEUE")||
       !number(in,count)||!count||count>1024*1024||in.get()!='\n')return false;
    std::string queue(count,'\0');
    if(!in.read(queue.data(),std::streamsize(count))||in.get()!='\n'||!staged.queue_.restore(queue,resume))return false;
    if(!tag(in,"BOOKINGS")||!number(in,count)||count>Queue::max_identities)return false;
    for(size_t j=0;j<count;j++){
        SourceId key=0;Booking b;int waiting=0;
        if(!tag(in,"B")||!number(in,key)||key<4||key>2000||!number(in,waiting)||waiting<0||waiting>1||
           !number(in,b.goal.x)||!number(in,b.goal.y)||!std::isfinite(b.goal.x)||!std::isfinite(b.goal.y)||
           b.goal.x<0||b.goal.x>=FW||b.goal.y<0||b.goal.y>=FH||
           !number(in,b.retry)||b.retry>max_counter)return false;
        b.waiting=waiting!=0;
        if(!staged.bookings_.emplace(key,b).second)return false;
    }
    if(!tag(in,"RETRY")||!number(in,count)||count>Queue::max_identities)return false;
    for(size_t j=0;j<count;j++){
        SourceId key=0;uint64_t t=0;
        if(!tag(in,"T")||!number(in,key)||!valid_source(key)||!number(in,t)||t>max_counter||
           !staged.next_attempt_.emplace(key,t).second)return false;
    }
    if(!tag(in,"RECENT")||!number(in,count)||count>Queue::max_identities)return false;
    for(size_t j=0;j<count;j++){
        SourceId key=0;Result r;int outcome=0,reason=0;
        if(!tag(in,"R")||!number(in,key)||!valid_source(key)||!number(in,outcome)||outcome<1||outcome>4||
           !number(in,reason)||reason<1||reason>6||!number(in,r.tick)||!number(in,r.death_a)||
           !number(in,r.death_b)||!number(in,r.delta_a)||!number(in,r.delta_b))return false;
        r.outcome=Outcome(outcome);r.reason=FinishReason(reason);
        if(!valid_result(r,staged.queue_.clock())||!staged.recent_.emplace(key,r).second)return false;
    }
    if(!tag(in,"END"))return false;
    in>>std::ws;if(!in.eof())return false;
    *this=std::move(staged);return true;
}
}
