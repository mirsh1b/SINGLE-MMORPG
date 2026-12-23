#include "ai_internal.hpp"
#include <limits>
namespace mmo::combat::ai {
namespace {
constexpr size_t limit=64;
void add(Brain&b,Ref ref,int64_t amount,uint64_t tick){
    if(!ref||amount<=0)return;
    for(auto&t:b.threat)if(t.actor==ref){t.value=std::min<int64_t>(INT32_MAX,t.value+amount);t.last_tick=tick;return;}
    if(b.threat.size()>=limit){
        auto min=std::min_element(b.threat.begin(),b.threat.end(),[](auto&a,auto&c){
            return std::tie(a.value,a.last_tick,a.actor)<std::tie(c.value,c.last_tick,c.actor);});
        if(min==b.threat.end()||min->value>=amount)return;
        *min={ref,amount,tick};return;
    }
    b.threat.push_back({ref,amount,tick});
}
}
void observe_events(Brain&b,Ref self,const std::vector<Event>& events,uint64_t tick){
    if(b.owner&&b.owner!=self)b=Brain{};
    if(!b.owner){b.owner=self;b.next_scan=tick+self.id%5;b.next_plan=tick+self.id%17;b.last_progress_tick=tick;}
    for(const auto& e:events){
        if(e.id==0||e.id<=b.last_event)continue;
        b.last_event=e.id;
        if(e.kind==EventKind::death){
            b.threat.erase(std::remove_if(b.threat.begin(),b.threat.end(),[&](auto&t){return t.actor==e.target;}),b.threat.end());
            if(e.target==self){b.threat.clear();b.target={};b.phase=Phase::patrol;}
        }
        if(e.kind==EventKind::hit&&e.target==self&&e.source!=self)
            add(b,e.source,e.amount,e.tick);
        if(e.kind==EventKind::heal&&self.kind==Kind::creature&&e.source!=self&&
           detail::threat_value(b,e.target)>0)
            add(b,e.source,e.amount/2,e.tick);
        if(e.kind==EventKind::threat&&e.target==self&&self.kind==Kind::creature&&e.source!=self){
            int64_t top=1;for(auto&t:b.threat)top=std::max(top,t.value);
            // Real resolver taunt event raises relative threat, not damage.
            int64_t wanted=std::min<int64_t>(INT32_MAX,top*std::max(10000,e.amount)/10000);
            add(b,e.source,std::max<int64_t>(1,wanted-detail::threat_value(b,e.source)),e.tick);
        }
    }
    b.threat.erase(std::remove_if(b.threat.begin(),b.threat.end(),[&](auto&t){
        return tick>t.last_tick&&tick-t.last_tick>600;
    }),b.threat.end());
}
}
