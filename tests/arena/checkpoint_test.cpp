#include "../../native/arena/queue.hpp"
#include <cassert>
#include <iostream>
#include <map>
using namespace mmo;
using namespace arena;
Participant n(uint32_t id,uint32_t life=1){return {id,{combat::Kind::npc,id,life},12,{85000+int(id),76500+int(id)}};}
combat::Event death(const Participant&w,const Participant&l,uint64_t tick,uint64_t event_id){
    combat::Event e;e.id=event_id;e.tick=tick;e.kind=combat::EventKind::death;e.source=w.ref;e.target=l.ref;return e;
}
int main(){
    std::map<SourceId,Participant> people{{2,n(2)},{3,n(3)},{4,n(4)},{5,n(5)},{6,n(6)}};
    Lookup lookup=[&](SourceId key)->std::optional<Participant>{auto i=people.find(key);return i==people.end()?std::nullopt:std::optional<Participant>(i->second);};
    people[3].return_hp=33;people[3].return_energy=21;
    people[4].return_hp=56;people[4].return_energy=19;
    Queue q;
    auto add=[&](SourceId k,uint64_t time){assert(q.enqueue(people[k],time)==EnqueueCode::queued);};
    add(2,10);add(3,10);
    auto a=q.tick(11,lookup);assert(a.size()==1&&q.confirm_start(a[0].instance,12));
    auto done=q.resolve(a[0].instance,13,{death(people[2],people[3],13,101)});
    assert(done&&q.rating(2).wins==1&&q.rating(3).losses==1);
    // One return has actually happened, the other pending. Include an active
    // new duel and an unrelated lobby entry in the same persisted state.
    assert(q.ack_return(a[0].instance,2));
    add(4,14);add(5,14);
    auto b=q.tick(15,lookup);assert(b.size()==1&&b[0].instance>a[0].instance);
    assert(q.confirm_start(b[0].instance,16));add(6,17);
    const auto snapshot=q.checkpoint();
    Queue resume;
    assert(resume.restore(snapshot,true)&&resume.checkpoint()==snapshot);
    assert(resume.rating(2).elo==1016&&resume.rating(3).elo==984);
    assert(resume.pending_returns().size()==1&&resume.pending_returns()[0].member.source==3);
    assert(resume.pending_returns()[0].member.return_hp==33&&resume.pending_returns()[0].member.return_energy==21);
    assert(resume.match_for(4)->phase==Phase::active&&resume.queued(6));
    assert(!resume.resolve(a[0].instance,17,{death(people[2],people[3],17,101)}));
    assert(resume.rating(2).wins==1);
    // Safe default reload without restored Battle/space state: unfinished duel
    // aborted and two returns are created, no artificial victory or rating loss.
    Queue safe;
    assert(safe.restore(snapshot));
    auto cancelled=safe.match_for(4);
    assert(cancelled&&cancelled->phase==Phase::returning&&cancelled->result.reason==FinishReason::restart);
    assert(cancelled->a.return_hp==56&&cancelled->a.return_energy==19);
    assert(safe.pending_returns().size()==3);
    assert(safe.rating(4).elo==1000&&safe.rating(5).elo==1000);
    assert(safe.queued(6));
    const auto again=safe.checkpoint();
    assert(safe.restore(again)&&safe.checkpoint()==again); // no duplicate abort/result
    assert(safe.ack_return(a[0].instance,3));
    assert(safe.ack_return(b[0].instance,4)&&safe.ack_return(b[0].instance,5));
    assert(safe.pending_returns().empty()&&safe.matches().empty());
    assert(safe.cancel(6,17));
    people[3].ref.life=2;
    assert(safe.enqueue(people[2],18)==EnqueueCode::queued&&safe.enqueue(people[3],18)==EnqueueCode::queued);
    auto c=safe.tick(19,lookup);
    assert(c.size()==1&&c[0].instance>b[0].instance); // no reused space after save/return
    const auto preserved=safe.checkpoint();
    assert(!safe.restore(snapshot+"extra")&&safe.checkpoint()==preserved);
    assert(!safe.restore("SINGLE_ARENA 1 -1 0 0 0 0\n")&&safe.checkpoint()==preserved);
    assert(!safe.restore("SINGLE_ARENA 1 1 0 1 0 0\nR 2 3001 0 0 0\n")&&safe.checkpoint()==preserved);
    assert(!safe.restore("SINGLE_ARENA 1 1 0 2 0 0\nR 2 1000 0 0 0\nR 2 1000 0 0 0\n"));
    assert(!safe.restore("SINGLE_ARENA 1 1 0 0 2 0\nQ 4294967297 1 1 1 12 100 200 0\nQ 4294967298 1 1 2 12 110 200 0\n"));
    Queue final_id;
    assert(final_id.restore("SINGLE_ARENA 1 4294967296 0 0 0 0\n"));
    assert(final_id.enqueue(n(2),0)==EnqueueCode::queued&&final_id.enqueue(n(4),0)==EnqueueCode::queued);
    assert(final_id.tick(0,lookup).empty()); // fail closed: space ID cannot wrap to 0
    std::cout<<"ARENA CHECKPOINT: ratings, active/queued/partial returns, safe abort on restart, exact-once replay, monotonic space across saves, malformed/alias/overflow rejection PASS\n";
}
