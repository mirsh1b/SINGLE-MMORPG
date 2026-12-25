#include "queue.hpp"
#include <algorithm>
namespace mmo::arena {
namespace {
// Battle assigns unique, increasing IDs globally. The per-match watermark
// makes repeated processing idempotent and survives a mid-match checkpoint.
bool scores(const Match&m,const combat::Event&e,uint64_t tick){
    if(e.tick!=tick||e.id<=m.score.last_event||e.amount<=0)return false;
    const bool a=e.source==m.a.ref,b=e.source==m.b.ref;
    if(e.kind==combat::EventKind::hit)return (a&&e.target==m.b.ref)||(b&&e.target==m.a.ref);
    // In a duel there are no teammates: only legitimate self-healing counts.
    return e.kind==combat::EventKind::heal&&(a||b)&&e.source==e.target;
}
void add(uint64_t&total,int amount){total+=std::min(uint64_t(amount),score_limit-total);}
}
void record_score(Match&m,uint64_t tick,const std::vector<combat::Event>&events){
    if(!m.score.recorded||m.phase!=Phase::active)return;
    std::vector<const combat::Event*> ordered;
    for(const auto&e:events)if(scores(m,e,tick))ordered.push_back(&e);
    std::sort(ordered.begin(),ordered.end(),[](auto*a,auto*b){return a->id<b->id;});
    for(const auto*e:ordered){
        if(e->id<=m.score.last_event)continue;
        auto& row=e->source==m.a.ref?m.score.a:m.score.b;
        add(e->kind==combat::EventKind::hit?row.damage:row.healing,e->amount);
        m.score.last_event=e->id;
    }
}
std::optional<MatchReport> report(const Match&m,uint64_t now){
    if(!m.score.recorded||m.phase==Phase::transfer)return std::nullopt;
    const uint64_t end=m.phase==Phase::returning?m.result.tick:now;
    if(end<m.start_tick)return std::nullopt;
    return MatchReport{m.instance,m.a.source,m.b.source,end-m.start_tick,m.score.a,m.score.b};
}
}
