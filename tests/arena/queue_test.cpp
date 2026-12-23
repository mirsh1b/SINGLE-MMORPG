#include "../../native/arena/queue.hpp"
#include <cassert>
#include <iostream>
#include <limits>
#include <map>
using namespace mmo;
using namespace arena;

Participant npc(uint32_t id,int level=10,int x=85000,int y=76500,uint32_t life=1){
    return {id,{combat::Kind::npc,id,life},level,{x,y}};
}
Participant player(int slot=0,int level=10,uint32_t life=1){
    return {player_profile(slot),{combat::Kind::player,uint32_t(slot+1),life},level,{86050,76550}};
}
combat::Event ko(combat::Ref hitter,combat::Ref victim,uint64_t tick,uint64_t event_id){
    combat::Event e;e.id=event_id;e.tick=tick;e.kind=combat::EventKind::death;e.source=hitter;e.target=victim;return e;
}
int main(){
    using E=EnqueueCode;
    std::map<SourceId,Participant> live;
    Lookup lookup=[&](SourceId key)->std::optional<Participant>{
        auto i=live.find(key);return i==live.end()?std::nullopt:std::optional<Participant>(i->second);
    };
    Queue q;
    auto A=player(),B=npc(2);
    live[A.source]=A;live[B.source]=B;
    assert(!valid_source(0)&&!valid_source(1)&&!valid_source(2001)&&!valid_source(profile_base+6));
    assert(q.enqueue({0,A.ref,10,{1,2}},0)==E::invalid);
    assert(q.enqueue({A.source,{combat::Kind::npc,1,1},10,{1,2}},0)==E::invalid);
    assert(q.enqueue(npc(3,101),0)==E::invalid);
    assert(q.enqueue(npc(3,1,-1,0),0)==E::invalid);
    assert(q.enqueue(A,10)==E::queued);
    assert(valid_participant(player(4))&&!valid_participant({player_profile(4),A.ref,10,{1,2}}));
    assert(q.enqueue(A,10)==E::already_queued);
    assert(q.enqueue(player(1,10,2),10)==E::busy); // one physical player even across lives/profiles
    assert(q.enqueue(B,11)==E::queued);
    assert(q.enqueue(npc(3),9)==E::stale_tick);
    // Position changes while waiting; only the current physical return snapshot is used.
    live[A.source].return_pos={86200,76580};live[A.source].return_hp=47;live[A.source].return_energy=19;
    auto pairs=q.tick(12,lookup);
    assert(pairs.size()==1&&pairs[0].a.source==A.source&&pairs[0].b.source==B.source);
    const auto first=pairs[0].instance;assert(first!=0&&pairs[0].phase==Phase::transfer);
    assert((pairs[0].a.return_pos==Position{86200,76580}));
    assert(pairs[0].a.return_hp==47&&pairs[0].a.return_energy==19);
    assert(!q.queued(A.source)&&q.match_for(A.source));
    assert(!q.cancel(A.source,12));
    assert(!q.resolve(first,12,{ko(A.ref,B.ref,12,10)}));
    assert(q.confirm_start(first,13)&&!q.confirm_start(first,13));
    // Stale tick, wrong killer and wrong life cannot rate a duel.
    assert(!q.resolve(first,14,{ko(A.ref,B.ref,13,11)}));
    assert(!q.resolve(first,14,{ko(npc(3).ref,B.ref,14,12)}));
    assert(!q.resolve(first,14,{ko(A.ref,npc(2,10,1,1,2).ref,14,13)}));
    auto hit=ko(A.ref,B.ref,14,14);hit.kind=combat::EventKind::hit;
    assert(!q.resolve(first,14,{hit}));
    assert(q.rating(A.source).elo==1000&&q.rating(B.source).elo==1000);
    const auto result=q.resolve(first,15,{ko(A.ref,B.ref,15,20)});
    assert(result&&result->outcome==Outcome::a_win&&result->delta_a==16&&result->death_b==20);
    assert(q.rating(A.source).elo==1016&&q.rating(A.source).wins==1);
    assert(q.rating(B.source).elo==984&&q.rating(B.source).losses==1);
    assert(!q.resolve(first,15,{ko(A.ref,B.ref,15,20)}));
    assert(!q.abort(first,15));
    assert(q.pending_returns().size()==2&&q.match_for(A.source)->phase==Phase::returning);
    assert(q.enqueue(A,15)==E::busy);
    assert(!q.ack_return(first,123));
    assert(q.ack_return(first,A.source)&&!q.ack_return(first,A.source));
    assert(q.pending_returns().size()==1&&!q.match_for(A.source));
    assert(q.ack_return(first,B.source)&&q.pending_returns().empty()&&q.matches().empty());
    assert(!q.resolve(first,15,{ko(A.ref,B.ref,15,20)}));
    assert(q.rating(A.source).wins==1);

    // Oldest waiting entrant A chooses closest rating C, not older B.
    auto C=npc(3);live[C.source]=C;
    live[B.source].ref.life=2;B=live[B.source];
    assert(q.enqueue(A,16)==E::queued&&q.enqueue(B,17)==E::queued&&q.enqueue(C,18)==E::queued);
    auto second=q.tick(19,lookup);
    assert(second.size()==1&&second[0].a.source==A.source&&second[0].b.source==C.source);
    auto id=second[0].instance;assert(id>first&&q.queued(B.source));
    assert(q.cancel(B.source,19)&&!q.cancel(B.source,19));
    assert(q.confirm_start(id,20));
    auto tie=q.resolve(id,21,{ko(A.ref,C.ref,21,30),ko(C.ref,A.ref,21,31)});
    assert(tie&&tie->outcome==Outcome::draw&&tie->death_a==31&&tie->death_b==30);
    assert(q.rating(A.source).draws==1&&q.rating(C.source).draws==1);
    assert(q.rating(A.source).elo+q.rating(C.source).elo==2016);
    assert(q.ack_return(id,C.source)&&q.ack_return(id,A.source));

    // Level windows widen only after BOTH entries have waited; no level 1 vs 100.
    Queue w;auto D=npc(4,10),F=npc(5,14);live[D.source]=D;live[F.source]=F;
    assert(w.enqueue(D,0)==E::queued&&w.enqueue(F,100)==E::queued);
    assert(w.tick(100,lookup).empty()&&w.tick(300,lookup).empty());
    auto widened=w.tick(400,lookup);assert(widened.size()==1);
    assert(w.abort(widened[0].instance,401)&&w.match_for(D.source)->result.reason==FinishReason::cancelled);
    assert(w.rating(D.source).elo==1000&&w.rating(F.source).elo==1000);
    assert(w.pending_returns().size()==2);
    assert(w.ack_return(widened[0].instance,D.source)&&w.ack_return(widened[0].instance,F.source));

    Queue timed;assert(timed.enqueue(D,0)==E::queued);
    assert(timed.tick(Queue::queue_timeout,lookup).empty()&&!timed.queued(D.source));
    assert(timed.enqueue(D,2000)==E::queued&&timed.enqueue(npc(6,10),2000)==E::queued);
    live[6]=npc(6,10);
    auto t=timed.tick(2001,lookup);assert(t.size()==1);
    timed.tick(2001+Queue::transfer_timeout,lookup);
    auto timeout=timed.match_for(D.source);
    assert(timeout&&timeout->phase==Phase::returning&&timeout->result.reason==FinishReason::transfer_failed);
    assert(!timed.confirm_start(t[0].instance,2100));
    assert(timed.ack_return(t[0].instance,D.source)&&timed.ack_return(t[0].instance,6));
    assert(timed.enqueue(D,2101)==E::queued&&timed.enqueue(live[6],2101)==E::queued);
    t=timed.tick(2102,lookup);assert(t.size()==1&&timed.confirm_start(t[0].instance,2103));
    timed.tick(2103+Queue::duel_timeout,lookup);
    timeout=timed.match_for(D.source);
    assert(timeout&&timeout->result.reason==FinishReason::timeout&&timeout->result.delta_a==0);
    assert(timed.rating(D.source).elo==1000&&timed.rating(6).elo==1000);

    Queue stale;assert(stale.enqueue(D,1)==E::queued);
    live[D.source].ref.life=2;
    assert(stale.tick(2,lookup).empty()&&!stale.queued(D.source));
    assert(expected_score_bp(1000,1000)==5000);
    assert(expected_score_bp(1400,1000)==9091&&expected_score_bp(1000,1400)==909);
    for(int a:{100,999,1000,1025,3000})for(int b:{100,975,1000,1049,3000})
        assert(expected_score_bp(a,b)+expected_score_bp(b,a)==10000);
    assert(expected_score_bp(std::numeric_limits<int>::max(),std::numeric_limits<int>::min())==9901);
    std::cout<<"ARENA QUEUE: registration identity, deterministic Elo-nearest pairing, wait widening, unique nonzero IDs, exact current returns, death/double-KO once, rejects and neutral cancellation/timeouts PASS\n";
}
