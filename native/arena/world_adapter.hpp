#pragma once
#include "geometry.hpp"
#include "queue.hpp"
#include <map>
#include <optional>
namespace mmo {class World;struct Actor;}
namespace mmo::arena {
struct WorldStatus {
    bool near_registration=false,can_register=false,in_queue=false,in_match=false,pending_return=false;
    uint64_t waited_ticks=0;
    Rating ladder{};
    InstanceId instance=0;
    Phase phase=Phase::transfer;
    SourceId opponent=0;
    combat::Ref opponent_ref{};
    int opponent_level=0;
    Result result{};
    std::optional<MatchReport> report;
};
class WorldAdapter {
public:
    bool accepts_space(InstanceId s)const{return s!=0&&queue_.matches().count(s)>0;}
    bool owns_space(InstanceId,combat::Ref)const;
    bool owns_source_space(InstanceId,SourceId)const;
    Actor projected_player(const World&)const;
    std::string player_checkpoint(const World&)const;
    bool restore_player(World&,std::string_view)const;
    bool validate_restored(const World&)const;
    WorldStatus status(const World&,const Actor&)const;
    EnqueueCode enqueue(World&,Actor&,bool consent);
    bool cancel(World&,Actor&); // only waiting: an active losing fighter cannot evade Elo
    bool leave_profile(World&); // graceful offline logout aborts unfinished duel
    bool npc_lobby_step(World&,Actor&);
    bool npc_lobby_busy(const World&,const Actor&)const;
    void prepare(World&);
    void after_battle(World&);
    std::string checkpoint()const;
    bool restore(std::string_view,bool resume=false);
    bool migrate_legacy_clock(const World&);
    std::vector<ReturnOrder> returns()const{return queue_.pending_returns();}
    std::optional<Match> match_for(SourceId key)const{return queue_.match_for(key);}
    Rating rating(SourceId key)const{return queue_.rating(key);}
private:
    struct Booking {bool waiting=false;Vec goal{};uint64_t retry=0;};
    Queue queue_;
    std::map<SourceId,Booking> bookings_;
    std::map<SourceId,uint64_t> next_attempt_;
    std::map<SourceId,Result> recent_;
    std::map<SourceId,MatchReport> recent_reports_;
    static const Interior* room(const World&);
    static Vec desk(const Interior&);
    static const Actor* find(const World&,SourceId);
    static Actor* find(World&,SourceId);
    static bool eligible(const World&,const Actor&,bool require_desk);
    static bool available(const World&,const Actor&);
    static Participant snapshot(const World&,const Actor&);
    bool route(World&,Actor&,Vec);
    void returns_now(World&);
    void transfer(World&,const Match&);
};
}
