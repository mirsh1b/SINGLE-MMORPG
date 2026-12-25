#include "queue.hpp"
#include <algorithm>
#include <charconv>
#include <limits>
#include <locale>
#include <set>
#include <sstream>
#include <type_traits>

namespace mmo::arena {
namespace {
constexpr int min_elo=100,max_elo=3000;
struct Reader {
    std::string_view input;
    std::string_view word(){
        auto first=input.find_first_not_of(" \t\r\n");
        if(first==std::string_view::npos){input={};return {};}
        input.remove_prefix(first);
        auto end=input.find_first_of(" \t\r\n");
        if(end==std::string_view::npos){auto w=input;input={};return w;}
        auto w=input.substr(0,end);input.remove_prefix(end);return w;
    }
    template<class T>bool number(T&value){
        static_assert(std::is_integral<T>::value,"integer field");
        auto text=word();
        if(text.empty())return false;
        auto pair=std::from_chars(text.data(),text.data()+text.size(),value);
        return pair.ec==std::errc{}&&pair.ptr==text.data()+text.size();
    }
    bool marker(std::string_view expected){return word()==expected;}
};
void member(std::ostream& out,const Participant&p){
    out<<p.source<<' '<<int(p.ref.kind)<<' '<<p.ref.id<<' '<<p.ref.life<<' '
       <<p.level<<' '<<p.return_pos.x_centi<<' '<<p.return_pos.y_centi<<' '<<p.return_hp<<' '<<p.return_energy;
}
bool member(Reader&r,Participant&p,int version){
    int kind=0;
    if(!r.number(p.source)||!r.number(kind)||kind<1||kind>2||
       !r.number(p.ref.id)||!r.number(p.ref.life)||!r.number(p.level)||
       !r.number(p.return_pos.x_centi)||!r.number(p.return_pos.y_centi))return false;
    if(version>=2&&(!r.number(p.return_hp)||!r.number(p.return_energy)))return false;
    p.ref.kind=combat::Kind(kind);
    if(version==1&&p.ref.kind==combat::Kind::player&&p.ref.id==1&&valid_source(p.source)&&p.source>profile_base)
        p.ref.id=uint32_t(p.source-profile_base);
    return valid_participant(p);
}
bool valid_elo(int value){return value>=min_elo&&value<=max_elo;}
bool empty_result(const Result&r){
    return r.outcome==Outcome::none&&r.reason==FinishReason::none&&r.tick==0&&
        r.death_a==0&&r.death_b==0&&r.delta_a==0&&r.delta_b==0;
}
int expected_delta(const Match&m){
    const int score=m.result.outcome==Outcome::a_win?10000:m.result.outcome==Outcome::b_win?0:5000;
    const int raw=32*(score-expected_score_bp(m.a_elo,m.b_elo));
    const int delta=raw>=0?(raw+5000)/10000:-((-raw+5000)/10000);
    return std::clamp(delta,std::max(min_elo-m.a_elo,m.b_elo-max_elo),
                            std::min(max_elo-m.a_elo,m.b_elo-min_elo));
}
bool completed_valid(const Match&m,uint64_t last){
    const auto&r=m.result;
    if(r.tick<m.created_tick||r.tick>last||(m.a_returned&&m.b_returned))return false;
    if(r.outcome==Outcome::aborted){
        if(r.reason!=FinishReason::timeout&&r.reason!=FinishReason::transfer_failed&&r.reason!=FinishReason::restart&&r.reason!=FinishReason::cancelled)return false;
        if(r.death_a||r.death_b||r.delta_a||r.delta_b)return false;
        return m.start_tick==0||(m.start_tick>=m.created_tick&&m.start_tick<=r.tick);
    }
    if(m.start_tick<m.created_tick||m.start_tick>r.tick||r.tick-m.start_tick>Queue::duel_timeout)return false;
    if(r.delta_a!=expected_delta(m)||r.delta_b!=-r.delta_a)return false;
    switch(r.outcome){
    case Outcome::a_win:return r.reason==FinishReason::death&&!r.death_a&&r.death_b;
    case Outcome::b_win:return r.reason==FinishReason::death&&r.death_a&&!r.death_b;
    case Outcome::draw:return r.reason==FinishReason::double_ko&&r.death_a&&r.death_b&&r.death_a!=r.death_b;
    default:return false;
    }
}
}
std::string Queue::checkpoint()const {
    std::ostringstream s;s.imbue(std::locale::classic());
    s<<"SINGLE_ARENA 3 "<<next_instance_<<' '<<last_tick_<<' '<<ratings_.size()<<' '
     <<tickets_.size()<<' '<<matches_.size()<<'\n';
    for(const auto&[key,r]:ratings_)
        s<<"R "<<key<<' '<<r.elo<<' '<<r.wins<<' '<<r.losses<<' '<<r.draws<<'\n';
    for(const auto&[key,t]:tickets_){
        (void)key;s<<"Q ";member(s,t.member);s<<' '<<t.joined_tick<<'\n';
    }
    for(const auto&[id,m]:matches_){
        s<<"M "<<id<<' '<<int(m.phase)<<' '<<m.created_tick<<' '<<m.start_tick<<' '
         <<m.a_elo<<' '<<m.b_elo<<' '<<int(m.a_returned)<<' '<<int(m.b_returned)<<' ';
        member(s,m.a);s<<' ';member(s,m.b);
        const auto&r=m.result;
        s<<' '<<int(r.outcome)<<' '<<int(r.reason)<<' '<<r.tick<<' '<<r.death_a<<' '
         <<r.death_b<<' '<<r.delta_a<<' '<<r.delta_b<<' '<<int(m.score.recorded)<<' '<<m.score.last_event
         <<' '<<m.score.a.damage<<' '<<m.score.a.healing<<' '<<m.score.b.damage<<' '<<m.score.b.healing<<'\n';
    }
    return s.str();
}
bool Queue::restore(std::string_view data,bool resume){
    // Strict staging: malformed snapshots never partly replace live queue/rating.
    if(data.empty()||data.size()>1024*1024)return false;
    Reader r{data};int version=0;uint64_t nr=0,nq=0,nm=0;
    Queue next;
    if(!r.marker("SINGLE_ARENA")||!r.number(version)||(version<1||version>3)||
       !r.number(next.next_instance_)||next.next_instance_==0||
       next.next_instance_>uint64_t(std::numeric_limits<InstanceId>::max())+1||
       !r.number(next.last_tick_)||!r.number(nr)||!r.number(nq)||!r.number(nm)||
       nr>max_identities||nq>max_identities||nm>max_identities)return false;
    for(uint64_t i=0;i<nr;++i){
        SourceId key=0;Rating rating;
        if(!r.marker("R")||!r.number(key)||!valid_source(key)||
           !r.number(rating.elo)||!valid_elo(rating.elo)||!r.number(rating.wins)||
           !r.number(rating.losses)||!r.number(rating.draws)||
           !next.ratings_.emplace(key,rating).second)return false;
    }
    std::set<SourceId> occupied;
    std::set<std::pair<combat::Kind,uint32_t>> live;
    auto reserve=[&](const Participant&p){return occupied.insert(p.source).second&&live.emplace(p.ref.kind,p.ref.kind==combat::Kind::player?1:p.ref.id).second;};
    for(uint64_t i=0;i<nq;++i){
        Ticket t;
        if(!r.marker("Q")||!member(r,t.member,version)||!r.number(t.joined_tick)||
           t.joined_tick>next.last_tick_||!reserve(t.member)||
           !next.tickets_.emplace(t.member.source,t).second)return false;
    }
    for(uint64_t i=0;i<nm;++i){
        Match m;int phase=0,outcome=0,reason=0,ar=0,br=0;
        if(!r.marker("M")||!r.number(m.instance)||m.instance==0||m.instance>=next.next_instance_||
           !r.number(phase)||phase<0||phase>2||
           !r.number(m.created_tick)||m.created_tick>next.last_tick_||!r.number(m.start_tick)||
           !r.number(m.a_elo)||!valid_elo(m.a_elo)||!r.number(m.b_elo)||!valid_elo(m.b_elo)||
           !r.number(ar)||ar<0||ar>1||!r.number(br)||br<0||br>1||
           !member(r,m.a,version)||!member(r,m.b,version)||m.a.source==m.b.source||(m.a.ref.kind==m.b.ref.kind&&(m.a.ref.kind==combat::Kind::player||m.a.ref.id==m.b.ref.id))||
           !r.number(outcome)||outcome<0||outcome>4||!r.number(reason)||reason<0||reason>6||
           !r.number(m.result.tick)||!r.number(m.result.death_a)||!r.number(m.result.death_b)||
           !r.number(m.result.delta_a)||!r.number(m.result.delta_b))return false;
        if(version>=3){
            int recorded=0;auto&score=m.score;
            if(!r.number(recorded)||recorded<0||recorded>1||!r.number(score.last_event)||
               !r.number(score.a.damage)||!r.number(score.a.healing)||!r.number(score.b.damage)||!r.number(score.b.healing))return false;
            const bool amounts=score.a.damage||score.a.healing||score.b.damage||score.b.healing;
            if(score.a.damage>score_limit||score.a.healing>score_limit||score.b.damage>score_limit||score.b.healing>score_limit||
               bool(score.last_event)!=amounts||(!recorded&&amounts)||(recorded&&phase==int(Phase::transfer)))return false;
            score.recorded=recorded!=0;
        }
        m.phase=Phase(phase);m.a_returned=bool(ar);m.b_returned=bool(br);
        m.result.outcome=Outcome(outcome);m.result.reason=FinishReason(reason);
        if(m.phase!=Phase::returning){
            if(m.a_returned||m.b_returned||!empty_result(m.result))return false;
            if(m.phase==Phase::transfer&&m.start_tick!=0)return false;
            if(m.phase==Phase::active&&(m.start_tick<m.created_tick||m.start_tick>next.last_tick_))return false;
            if(next.rating(m.a.source).elo!=m.a_elo||next.rating(m.b.source).elo!=m.b_elo)return false;
        }else{
            if(!completed_valid(m,next.last_tick_))return false;
            if(m.result.outcome!=Outcome::aborted&&
               (!next.ratings_.count(m.a.source)||!next.ratings_.count(m.b.source)))return false;
        }
        if(!m.a_returned&&!reserve(m.a))return false;
        if(!m.b_returned&&!reserve(m.b))return false;
        if(!next.matches_.emplace(m.instance,m).second)return false;
    }
    if(!r.word().empty()||occupied.size()>max_identities)return false;
    if(!resume||version==1)for(auto&[id,m]:next.matches_){
        (void)id;if(m.phase!=Phase::returning)next.mark_abort(m,next.last_tick_,FinishReason::restart);
    }
    *this=std::move(next);return true;
}
}
