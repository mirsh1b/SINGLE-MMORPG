#pragma once
#include "types.hpp"
#include <map>
#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

namespace mmo::combat {
class Battle {
public:
    SubmitCode submit(const Request&);
    // Exactly once per fixed World tick; views borrow authoritative
    // resources for this call only. Call even when no actor is rendered.
    bool step(uint64_t tick,std::vector<FighterView>& views,const Rules&);
    const std::vector<Event>& events()const{return events_;}
    Snapshot view(Ref)const;
    int move_bp(Ref)const;
    int move_bp(Ref,uint64_t tick)const;
    bool can_move(Ref ref)const{return move_bp(ref)>0;}
    // Transfer/respawn adapters can cancel pending actions explicitly.
    void cancel_actions(Ref,bool clear_target=true);
    void clear_transient(Ref);
    void retire(Ref); // old life only, after analogous world identity transition
    uint64_t last_tick()const{return last_tick_;}
    std::string checkpoint()const;
    bool restore(std::string_view,const std::vector<FighterView>&,const Rules&);
private:
    struct Frame;
    struct Impact;
    std::map<Ref,Snapshot> states_;
    std::map<Ref,std::vector<Request>> queue_;
    size_t queued_=0;
    std::vector<Event> events_;
    uint64_t last_tick_=0,next_event_=1;
    void emit(EventKind,Ref,Ref={},SkillId=0,uint64_t serial=0,int amount=0,
              RejectReason=RejectReason::none,EffectKind=EffectKind::none);
    void process_request(const Request&,Frame&,const Rules&);
    void start_autos(Frame&,const Rules&);
    void resolve_impacts(Frame&,const Rules&);
    void apply_effect(EffectKind,uint16_t,int,const Impact&,Frame&,const Rules&);
};
}
