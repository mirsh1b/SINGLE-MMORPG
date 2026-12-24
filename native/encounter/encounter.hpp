#pragma once
#include "../combat/battle.hpp"
#include "../combat/ai.hpp"
#include "../items/loot.hpp"
#include "../core/terrain.hpp"
#include <map>
#include <string>
#include <string_view>

namespace mmo { class World; struct Actor; }
namespace mmo::combat {
struct FighterRead {
    Ref ref{};
    std::string name;
    uint8_t job=255;
    int level=1,hp=0,max_hp=1,resource=0,max_resource=0;
    uint32_t space=0;
    Vec pos{};
    bool alive=false;
};
}
namespace mmo::encounter {
class Encounter {
public:
    explicit Encounter(uint32_t seed=52):seed_(seed),loot_(seed){}
    void initialize(World&);
    void prepare(World&); // AI intentions + actual NPC/creature movement
    void resolve(World&); // tick resolver, events/loot/respawn bookkeeping
    combat::Ref actor_ref(const World&,const Actor&)const;
    combat::Ref player_ref(const World&)const;
    uint32_t space(const World&,const Actor&)const;
    bool transfer(World&,Actor&,uint32_t,Vec,bool refill);
    combat::SubmitCode command(World&,Actor&,combat::CommandKind,combat::Ref,combat::SkillId);
    std::vector<combat::FighterRead> read(const World&)const;
    combat::Snapshot view(combat::Ref ref)const{return battle_.view(ref);}
    const std::vector<combat::Event>& events()const{return battle_.events();}
    int move_bp(combat::Ref ref,uint64_t tick)const{return battle_.move_bp(ref,tick);}
    bool select_at(World&,Vec);
    bool cycle_target(World&);
    bool toggle_auto(World&);
    bool cast_skill(World&,combat::SkillId);
    void manual_move(World&);
    bool profile_available(const World&)const;
    void leave_profile(World&);
    void activate_profile(World&);
    const items::LootAuthority& loot()const{return loot_;}
    items::ClaimResult claim(World&,items::DeathKey);
    std::string checkpoint(const World&)const;
    bool restore(std::string_view,World&);
private:
    struct Life {
        uint32_t generation=1,space=0;
        uint64_t respawn_due=0,serial=0;
        int hp=0,resource=0; // used ONLY by creatures, Actor owns other HP/resource
        Vec home{};
    };
    struct Motion {
        combat::ai::Point goal{};
        bool active=false;
        std::vector<Vec> way; // creature path; actor route stored authoritatively in Actor
        size_t cursor=0;
        uint64_t retry=0;
    };
    using Key=std::pair<combat::Kind,uint32_t>;
    uint32_t seed_;
    combat::Battle battle_;
    items::LootAuthority loot_;
    std::map<Key,Life> lives_;
    std::map<combat::Ref,combat::ai::Brain> brains_;
    std::map<combat::Ref,Motion> motion_;
    combat::Ref pending_selection_{};
    uint64_t last_selected_tick_=0,last_manual_tick_=UINT64_MAX;
    Life& ensure(combat::Kind,uint32_t);
    const Life* life(combat::Kind,uint32_t)const;
    std::vector<combat::FighterView> views(World&);
    combat::SubmitCode player_command(World&,combat::CommandKind,combat::Ref={},combat::SkillId=0);
    void respawn(World&);
    void deaths(World&);
    unsigned camp_respawn_delay(const World&,int den,unsigned base,combat::Ref killing_actor)const;
    void move_actor(World&,Actor&,combat::ai::Decision);
    void move_creature(World&,size_t,combat::ai::Decision);
    void player_chase(World&);
    bool controlled_path(World&,Actor&,combat::ai::Point);
};
}
