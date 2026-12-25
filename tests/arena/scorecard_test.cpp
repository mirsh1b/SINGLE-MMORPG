#include "../../native/arena/queue.hpp"
#include <cassert>
#include <iostream>
#include <sstream>
#include <map>
using namespace mmo;
using namespace arena;
using combat::EventKind;
Participant npc(uint32_t id){return {id,{combat::Kind::npc,id,1},10,{85000,76500}};}
combat::Event event(EventKind kind,combat::Ref src,combat::Ref dst,uint64_t tick,uint64_t id,int amount=0){
    combat::Event e;e.kind=kind;e.source=src;e.target=dst;e.tick=tick;e.id=id;e.amount=amount;return e;
}
int main(){
    auto a=npc(7),b=npc(8),stranger=npc(9);Queue q;
    std::map<SourceId,Participant> live{{a.source,a},{b.source,b}};
    Lookup lookup=[&](SourceId key)->std::optional<Participant>{auto i=live.find(key);return i==live.end()?std::nullopt:std::optional<Participant>(i->second);};
    assert(q.enqueue(a,10)==EnqueueCode::queued&&q.enqueue(b,10)==EnqueueCode::queued);
    auto m=q.tick(11,lookup).at(0);assert(!report(m,11));
    assert(q.confirm_start(m.instance,12));
    auto active=[&](const Queue&queue,uint64_t now){return report(*queue.match_for(a.source),now);};
    auto card=active(q,12);assert(card&&card->elapsed_ticks==0&&card->a_score.damage==0&&card->b_score.healing==0);
    auto hit=event(EventKind::hit,a.ref,b.ref,13,101,17);
    auto heal=event(EventKind::heal,b.ref,b.ref,13,102,5);
    auto stale=b.ref;stale.life++;
    std::vector<combat::Event> events{heal,hit,hit,event(EventKind::hit,b.ref,a.ref,13,100,9),
        event(EventKind::hit,a.ref,stale,13,103,99),event(EventKind::hit,stranger.ref,a.ref,13,104,999),
        event(EventKind::heal,a.ref,b.ref,13,105,999),event(EventKind::hit,a.ref,b.ref,12,106,999),
        event(EventKind::hit,a.ref,b.ref,13,107,0),event(EventKind::hit,a.ref,b.ref,13,108,-1),
        event(EventKind::status,b.ref,a.ref,13,109,500)};
    assert(!q.resolve(m.instance,13,events));assert(!q.resolve(m.instance,13,events));
    card=active(q,13);assert(card&&card->elapsed_ticks==1&&card->a_score.damage==17&&card->b_score.damage==9&&card->b_score.healing==5);
    assert(card->a_score.healing==0);
    const auto mid=q.checkpoint();Queue resumed;
    assert(resumed.restore(mid,true)&&resumed.checkpoint()==mid);
    assert(!resumed.resolve(m.instance,13,events));assert(resumed.checkpoint()==mid);
    // Real end-of-match accounting uses the exact same event vector as Elo.
    auto fin=std::vector<combat::Event>{event(EventKind::hit,b.ref,a.ref,14,110,4),event(EventKind::hit,a.ref,b.ref,14,111,12),
      event(EventKind::death,b.ref,a.ref,14,112),event(EventKind::death,a.ref,b.ref,14,113)};
    auto result=resumed.resolve(m.instance,14,fin);assert(result&&result->outcome==Outcome::draw&&result->death_a==112&&result->death_b==113);
    card=active(resumed,99);assert(card&&card->elapsed_ticks==2&&card->a_score.damage==29&&card->b_score.damage==13&&card->b_score.healing==5);
    const auto completed=resumed.checkpoint();assert(!resumed.resolve(m.instance,14,fin)&&resumed.checkpoint()==completed);
    Queue returned;assert(returned.restore(completed)&&returned.checkpoint()==completed);
    assert(returned.rating(a.source).draws==1&&returned.rating(b.source).draws==1);
    assert(returned.ack_return(m.instance,a.source)&&returned.ack_return(m.instance,b.source));
    // Default restart safely aborts a live duel but keeps observed totals,
    // without synthesizing death or pretending a win.
    Queue aborted;assert(aborted.restore(mid,false));
    card=active(aborted,1000);assert(card&&card->elapsed_ticks==1&&card->a_score.damage==17);
    auto aborted_match=aborted.match_for(a.source);assert(aborted_match->result.reason==FinishReason::restart&&aborted_match->result.death_a==0&&aborted.rating(a.source).elo==1000);
    // Original v2 carried no scoreboard data; do not fabricate historical zeros.
    std::istringstream input(mid);std::ostringstream old;std::string line;
    while(std::getline(input,line)){
        if(line.rfind("SINGLE_ARENA 3 ",0)==0)line.replace(13,1,"2");
        if(line.rfind("M ",0)==0)for(int j=0;j<6;j++)line.erase(line.find_last_of(' '));
        old<<line<<'\n';
    }
    Queue migrated;assert(migrated.restore(old.str(),true)&&!active(migrated,13));
    assert(migrated.resolve(m.instance,14,fin)&&!active(migrated,14));
    // Invalid amounts fail atomically (the last six fields belong to the score).
    auto malformed=mid;auto pos=malformed.find_last_of(' ',malformed.size()-2);
    malformed.replace(pos+1,malformed.size()-pos-2,"18446744073709551615");
    assert(!resumed.restore(malformed)&&resumed.checkpoint()==completed);
    std::cout<<"ARENA SCORECARD: exact effective amounts, same-ref filtering, replay, double KO, time, migration, restart and malformed saves PASS\n";
}
