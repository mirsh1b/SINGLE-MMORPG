#include "queue.hpp"
#include <algorithm>
#include <array>
#include <cstdlib>
#include <limits>
#include <tuple>

namespace mmo::arena {
namespace {
constexpr int min_elo=100,max_elo=3000,kfactor=32;
constexpr uint64_t elapsed(uint64_t now,uint64_t then){return now>=then?now-then:0;}
constexpr bool profile(SourceId key){return key>profile_base&&key<=profile_base+5;}
bool same_identity(SourceId key,combat::Ref ref){
    return ref&&((profile(key)&&ref.kind==combat::Kind::player&&ref.id==key-profile_base)||
               (key>=2&&key<=2000&&ref.kind==combat::Kind::npc&&ref.id==key));
}
bool same_physical(combat::Ref a,combat::Ref b){return a.kind==b.kind&&(a.kind==combat::Kind::player||a.id==b.id);}
bool waiting_member(const Match&m,SourceId key){
    return (m.a.source==key&&!m.a_returned)||(m.b.source==key&&!m.b_returned);
}
int window(uint64_t age){return 100+int(std::min<uint64_t>(8,age/100))*25;}
int level_window(uint64_t age){return age>=300?5:3;}
void increment(uint32_t& v){if(v<std::numeric_limits<uint32_t>::max())++v;}
int rounded(int numerator){return numerator>=0?(numerator+5000)/10000:-((-numerator+5000)/10000);}
}

bool valid_source(SourceId key) noexcept {return (key>=2&&key<=2000)||profile(key);}
bool valid_participant(const Participant&p) noexcept {
    // Domain range only, not a physical world collision/registration proof.
    // Adapter verifies authoritative eligibility and actual overworld position.
    return valid_source(p.source)&&same_identity(p.source,p.ref)&&p.level>=1&&p.level<=100
        &&p.return_pos.x_centi>=0&&p.return_pos.x_centi<=100000000
        &&p.return_pos.y_centi>=0&&p.return_pos.y_centi<=100000000
        &&p.return_hp>0&&p.return_hp<=1000000000&&p.return_energy>=0&&p.return_energy<=1000000000;
}
int expected_score_bp(int self,int rival) noexcept {
    // Elo logistic samples, d=0..800 in steps of 25, integer interpolation.
    // Symmetry E(a,b)+E(b,a)=10000; identical across platforms and restarts.
    constexpr std::array<int,33> p={{5000,5359,5715,6063,6401,6725,7034,7325,7597,7850,8083,
        8296,8490,8666,8823,8965,9091,9203,9302,9390,9468,9536,9595,9648,9693,9733,
        9768,9799,9825,9848,9868,9886,9901}};
    const int64_t delta=int64_t(self)-int64_t(rival);
    const int d=int(std::min<int64_t>(800,delta<0?-delta:delta));
    const int i=d/25,rem=d%25;
    const int expected=i==32?p[32]:p[i]+(int(p[i+1]-p[i])*rem+12)/25;
    return delta<0?10000-expected:expected;
}
Rating Queue::rating(SourceId source)const noexcept {
    if(!valid_source(source))return {0,0,0,0};
    const auto it=ratings_.find(source);
    return it==ratings_.end()?Rating{}:it->second;
}
std::optional<Ticket> Queue::queued(SourceId key)const {
    auto it=tickets_.find(key);
    return it==tickets_.end()?std::nullopt:std::optional<Ticket>(it->second);
}
std::optional<Match> Queue::match_for(SourceId source)const {
    for(const auto& [id,m]:matches_){(void)id;if(waiting_member(m,source))return m;}
    return std::nullopt;
}
bool Queue::ref_busy(combat::Ref ref)const {
    // Player profile switching must not alias an outstanding physical fighter.
    for(const auto& [id,t]:tickets_){(void)id;if(same_physical(t.member.ref,ref))return true;}
    for(const auto& [id,m]:matches_){
        (void)id;
        if((!m.a_returned&&same_physical(m.a.ref,ref))||(!m.b_returned&&same_physical(m.b.ref,ref)))return true;
    }
    return false;
}
bool Queue::sync(uint64_t now){
    if(now<last_tick_)return false;
    last_tick_=now;return true;
}
EnqueueCode Queue::enqueue(Participant member,uint64_t now){
    if(!valid_participant(member))return EnqueueCode::invalid;
    if(!sync(now))return EnqueueCode::stale_tick;
    if(tickets_.count(member.source))return EnqueueCode::already_queued;
    if(match_for(member.source)||ref_busy(member.ref))return EnqueueCode::busy;
    if(tickets_.size()>=max_identities)return EnqueueCode::full;
    tickets_.emplace(member.source,Ticket{member,now});
    return EnqueueCode::queued;
}
bool Queue::cancel(SourceId key,uint64_t now){
    return valid_source(key)&&sync(now)&&tickets_.erase(key)>0;
}
std::vector<Match> Queue::tick(uint64_t now,const Lookup& lookup,size_t max_new){
    std::vector<Match> started;
    if(!sync(now))return started;
    for(auto& [id,m]:matches_){
        (void)id;
        if(m.phase==Phase::transfer&&elapsed(now,m.created_tick)>=transfer_timeout)
            mark_abort(m,now,FinishReason::transfer_failed);
        else if(m.phase==Phase::active&&elapsed(now,m.start_tick)>=duel_timeout)
            mark_abort(m,now,FinishReason::timeout);
    }
    for(auto i=tickets_.begin();i!=tickets_.end();){
        auto&t=i->second;
        if(elapsed(now,t.joined_tick)>=queue_timeout){i=tickets_.erase(i);continue;}
        if(lookup){
            auto live=lookup(i->first);
            if(!live||!valid_participant(*live)||live->source!=i->first||live->ref!=t.member.ref){
                i=tickets_.erase(i);continue;
            }
            t.member=*live; // match-start position, not stale queue-entry coordinates.
        }
        ++i;
    }
    if(!lookup||tickets_.size()<2||!max_new)return started;
    std::vector<SourceId> order;
    order.reserve(tickets_.size());
    for(const auto&[key,t]:tickets_){(void)t;order.push_back(key);}
    std::sort(order.begin(),order.end(),[&](SourceId a,SourceId b){
        return std::make_tuple(tickets_.at(a).joined_tick,a)<std::make_tuple(tickets_.at(b).joined_tick,b);
    });
    for(SourceId a:order){
        if(started.size()>=max_new||next_instance_>std::numeric_limits<InstanceId>::max())break;
        auto found=tickets_.find(a);if(found==tickets_.end())continue;
        const Ticket& A=found->second;
        const int ae=rating(a).elo;
        const auto age_a=elapsed(now,A.joined_tick);
        SourceId best=0;
        auto score=std::make_tuple(std::numeric_limits<int>::max(),std::numeric_limits<int>::max(),
                                   std::numeric_limits<uint64_t>::max(),std::numeric_limits<SourceId>::max());
        for(const auto&[b,B]:tickets_){
            if(b==a||same_physical(B.member.ref,A.member.ref))continue;
            const auto age_b=elapsed(now,B.joined_tick);
            const int gap=std::abs(ae-rating(b).elo),levels=std::abs(A.member.level-B.member.level);
            if(gap>std::min(window(age_a),window(age_b))||
               levels>std::min(level_window(age_a),level_window(age_b)))continue;
            auto next=std::make_tuple(gap,levels,B.joined_tick,b);
            if(next<score){score=next;best=b;}
        }
        if(!best)continue;
        Match m;
        m.instance=InstanceId(next_instance_++);
        m.a=A.member;m.b=tickets_.at(best).member;m.created_tick=now;
        m.a_elo=ae;m.b_elo=rating(best).elo;
        matches_.emplace(m.instance,m);
        tickets_.erase(a);tickets_.erase(best);
        started.push_back(m);
    }
    return started;
}
bool Queue::confirm_start(InstanceId id,uint64_t now){
    if(!sync(now))return false;
    auto it=matches_.find(id);
    if(it==matches_.end()||it->second.phase!=Phase::transfer)return false;
    auto&m=it->second;
    if(elapsed(now,m.created_tick)>=transfer_timeout){
        mark_abort(m,now,FinishReason::transfer_failed);return false;
    }
    m.phase=Phase::active;m.start_tick=now;return true;
}
Result Queue::rate(Match&m,Outcome outcome,uint64_t now,uint64_t dead_a,uint64_t dead_b){
    auto&A=ratings_.try_emplace(m.a.source,Rating{}).first->second;
    auto&B=ratings_.try_emplace(m.b.source,Rating{}).first->second;
    const int actual=outcome==Outcome::a_win?10000:outcome==Outcome::b_win?0:5000;
    int delta=rounded(kfactor*(actual-expected_score_bp(A.elo,B.elo)));
    // Keep both ratings bounded without creating rating points at limits.
    delta=std::clamp(delta,std::max(min_elo-A.elo,B.elo-max_elo),
                           std::min(max_elo-A.elo,B.elo-min_elo));
    A.elo+=delta;B.elo-=delta;
    if(outcome==Outcome::a_win){increment(A.wins);increment(B.losses);}
    else if(outcome==Outcome::b_win){increment(B.wins);increment(A.losses);}
    else{increment(A.draws);increment(B.draws);}
    const auto why=outcome==Outcome::draw?FinishReason::double_ko:FinishReason::death;
    m.result={outcome,why,now,dead_a,dead_b,delta,-delta};
    m.phase=Phase::returning;return m.result;
}
std::optional<Result> Queue::resolve(InstanceId id,uint64_t now,const std::vector<combat::Event>& events){
    if(!sync(now))return std::nullopt;
    auto it=matches_.find(id);
    if(it==matches_.end()||it->second.phase!=Phase::active)return std::nullopt;
    auto&m=it->second;
    if(now<m.start_tick||elapsed(now,m.start_tick)>duel_timeout)return std::nullopt;
    uint64_t dead_a=0,dead_b=0;
    for(const auto&e:events){
        if(e.kind!=combat::EventKind::death||!e.id||e.tick!=now)continue;
        if(e.source==m.b.ref&&e.target==m.a.ref&&(!dead_a||e.id<dead_a))dead_a=e.id;
        if(e.source==m.a.ref&&e.target==m.b.ref&&(!dead_b||e.id<dead_b))dead_b=e.id;
    }
    if((!dead_a&&!dead_b)||(dead_a&&dead_a==dead_b))return std::nullopt;
    const Outcome result=dead_a&&dead_b?Outcome::draw:dead_a?Outcome::b_win:Outcome::a_win;
    return rate(m,result,now,dead_a,dead_b);
}
void Queue::mark_abort(Match&m,uint64_t now,FinishReason why){
    m.phase=Phase::returning;
    m.result={Outcome::aborted,why,now,0,0,0,0};
}
bool Queue::abort(InstanceId id,uint64_t now,FinishReason why){
    if(why!=FinishReason::timeout&&why!=FinishReason::transfer_failed&&why!=FinishReason::restart&&why!=FinishReason::cancelled)return false;
    if(!sync(now))return false;
    auto it=matches_.find(id);
    if(it==matches_.end()||it->second.phase==Phase::returning)return false;
    mark_abort(it->second,now,why);return true;
}
std::vector<ReturnOrder> Queue::pending_returns()const {
    std::vector<ReturnOrder> out;
    for(const auto&[id,m]:matches_)if(m.phase==Phase::returning){
        if(!m.a_returned)out.push_back({id,m.a,m.result});
        if(!m.b_returned)out.push_back({id,m.b,m.result});
    }
    return out;
}
bool Queue::ack_return(InstanceId id,SourceId key){
    auto it=matches_.find(id);
    if(it==matches_.end()||it->second.phase!=Phase::returning)return false;
    auto&m=it->second;
    if(m.a.source==key&&!m.a_returned)m.a_returned=true;
    else if(m.b.source==key&&!m.b_returned)m.b_returned=true;
    else return false;
    if(m.a_returned&&m.b_returned)matches_.erase(it);
    return true;
}
}
