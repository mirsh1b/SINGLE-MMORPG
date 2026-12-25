#pragma once
#include "../combat/types.hpp"
#include <cstdint>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace mmo::arena {
// Same ownership namespace as inventories. Actor 1 is NOT a persistent
// character identity; each of the five player profiles has a distinct rating.
using SourceId=uint64_t;
using InstanceId=uint32_t;
constexpr SourceId profile_base=uint64_t(1)<<32;
constexpr SourceId player_profile(int slot){
    return slot>=0&&slot<5?profile_base+SourceId(slot)+1:0;
}
struct Position {
    int32_t x_centi=0,y_centi=0;
    friend bool operator==(Position a,Position b){return a.x_centi==b.x_centi&&a.y_centi==b.y_centi;}
};
struct Participant {
    SourceId source=0;
    combat::Ref ref{};
    int level=1;
    Position return_pos{};
    int return_hp=1,return_energy=0; // captured before duel refill, restored on return
};
struct Rating {int elo=1000;uint32_t wins=0,losses=0,draws=0;};
struct Ticket {Participant member;uint64_t joined_tick=0;};
enum class Phase:uint8_t { transfer=0,active=1,returning=2 };
enum class Outcome:uint8_t { none=0,a_win=1,b_win=2,draw=3,aborted=4 };
enum class FinishReason:uint8_t { none=0,death=1,double_ko=2,timeout=3,transfer_failed=4,restart=5,cancelled=6 };
struct Result {
    Outcome outcome=Outcome::none;
    FinishReason reason=FinishReason::none;
    uint64_t tick=0,death_a=0,death_b=0; // Event IDs; a/b identify each victim.
    int delta_a=0,delta_b=0;
};
// Exact effective amounts emitted by Battle; no inferred damage from max HP.
struct ScoreTotals {uint64_t damage=0,healing=0;};
inline constexpr uint64_t score_limit=uint64_t(INT64_MAX);
struct CombatScore {
    bool recorded=false; // old saves lack a complete event history
    uint64_t last_event=0;
    ScoreTotals a{},b{};
};
struct Match {
    InstanceId instance=0; // also FighterView.space; 0 belongs to overworld
    Participant a{},b{};
    uint64_t created_tick=0,start_tick=0;
    Phase phase=Phase::transfer;
    int a_elo=1000,b_elo=1000;
    Result result{};
    bool a_returned=false,b_returned=false;
    CombatScore score{};
};
struct MatchReport {
    InstanceId instance=0;
    SourceId a=0,b=0;
    uint64_t elapsed_ticks=0;
    ScoreTotals a_score{},b_score{};
};
std::optional<MatchReport> report(const Match&,uint64_t now);
void record_score(Match&,uint64_t,const std::vector<combat::Event>&);
struct ReturnOrder {InstanceId instance;Participant member;Result result;};
enum class EnqueueCode:uint8_t { queued,invalid,already_queued,busy,full,stale_tick };
// Called only for an existing ticket. Returns current live Ref, level and
// actual overworld position if still eligible. Absent/in-combat/dead/logout
// must return nullopt. The adapter verifies registration before enqueue.
using Lookup=std::function<std::optional<Participant>(SourceId)>;

class Queue {
public:
    static constexpr uint64_t queue_timeout=1800;   // 3 minutes, 10 Hz
    static constexpr uint64_t transfer_timeout=50;  // 5 seconds
    static constexpr uint64_t duel_timeout=1800;    // no fabricated timer victory
    static constexpr size_t max_identities=2004;
    EnqueueCode enqueue(Participant,uint64_t tick);
    bool cancel(SourceId,uint64_t tick); // lobby only, no Elo penalty
    // Run after Battle.step + resolve in the same authoritative World tick.
    // Adapter can rate-limit pairing; no screen/camera dependence.
    std::vector<Match> tick(uint64_t,const Lookup&,size_t max_new=16);
    bool confirm_start(InstanceId,uint64_t tick); // after both physically transferred
    // Pass committed Death events of the same Battle step, never UI requests.
    // A match is rated once; simultaneous opposing deaths produce a draw.
    std::optional<Result> resolve(InstanceId,uint64_t tick,const std::vector<combat::Event>&);
    bool abort(InstanceId,uint64_t tick,FinishReason=FinishReason::cancelled);
    std::vector<ReturnOrder> pending_returns()const;
    bool ack_return(InstanceId,SourceId); // ONLY after actual transfer verified by adapter
    Rating rating(SourceId)const noexcept;
    std::optional<Ticket> queued(SourceId)const;
    std::optional<Match> match_for(SourceId)const;
    const std::map<InstanceId,Match>& matches()const{return matches_;}
    uint64_t clock()const{return last_tick_;}
    bool allocated(InstanceId id)const{return id>0&&id<next_instance_;}
    // Atomic world snapshot must include this alongside actor spaces/positions,
    // battle snapshots, player profiles, and economy. Never publish result separately.
    // Default load aborts unfinished duels without Elo and persists safe returns.
    // Resume true requires separately restoring authoritative space + battle state.
    std::string checkpoint()const;
    bool restore(std::string_view,bool resume_unfinished=false);
private:
    std::map<SourceId,Rating> ratings_;
    std::map<SourceId,Ticket> tickets_;
    std::map<InstanceId,Match> matches_;
    uint64_t next_instance_=1,last_tick_=0; // uint64 prevents wrapping uint32 ID space
    bool ref_busy(combat::Ref)const;
    Result rate(Match&,Outcome,uint64_t,uint64_t,uint64_t);
    void mark_abort(Match&,uint64_t,FinishReason);
    bool sync(uint64_t now);
};
// Integer logistic approximation with deterministic 25-Elo samples.
int expected_score_bp(int self_elo,int rival_elo) noexcept;
bool valid_source(SourceId) noexcept;
bool valid_participant(const Participant&) noexcept;
}
