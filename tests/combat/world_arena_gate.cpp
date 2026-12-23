#include "../../native/core/world.hpp"
#include <cassert>
#include <algorithm>
#include <iostream>
#include <set>
#include <memory>
#include <chrono>
using namespace mmo;
using namespace mmo::combat;
using namespace mmo::arena;
namespace {
const FighterRead* get(const std::vector<FighterRead>&v,Ref r){for(auto&a:v)if(a.ref==r)return &a;return nullptr;}
struct Base {std::unique_ptr<World> world;Ref hero,opponent;uint32_t space=0;items::OwnerId opponent_owner=0;Actor original;Rating prior_player,prior_opponent;};
Base prepare(Job job){
    auto w=std::make_unique<World>(8,52);w->select(job);assert(w->use_profile(0,job));
    const auto&rooms=w->terrain().interiors();
    auto r=std::find_if(rooms.begin(),rooms.end(),[](auto&v){return v.id==3;});
    assert(r!=rooms.end());
    Vec desk{r->stop_x+.5,r->stop_y+.5};
    assert(w->arena_enqueue(true)==EnqueueCode::invalid);
    // M2's independently verified saved-position fixture starts just outside
    // reception, not inside the arena or on top of a match. From here the
    // hero physically walks to the desk, queue and NPC volunteer are real.
    w->player().pos={r->door_x+.5,r->door_y+1.5};
    assert(w->terrain().clear(w->player().pos)&&distance(w->player().pos,desk)>1.6);
    assert(w->go_to(desk));
    for(int t=0;t<1200&&distance(w->player().pos,desk)>.1;t++)w->tick();
    assert(distance(w->player().pos,desk)<.25&&w->arena_status().can_register);
    assert(w->arena_enqueue(true)==EnqueueCode::queued);
    assert(w->arena_cancel());
    w->player().hp-=3;w->player().energy-=5; // deliberate valid saved vitality checkpoint
    assert(w->arena_enqueue(true)==EnqueueCode::queued);
    for(int t=0;t<1795&&!w->arena_status().in_match;t++)w->tick();
    auto s=w->arena_status();
    if(!s.in_match){std::cerr<<"No volunteer within queue window for class "<<int(job)<<" at tick "<<w->tick_count()<<std::endl;return {};}
    assert(s.instance!=0&&w->combat_space(w->player())==s.instance);
    auto hero=w->player_ref();assert(w->arena_owns_space(s.instance,hero)&&w->arena_owns_space(s.instance,s.opponent_ref));
    auto projection=w->arena_player_projection();
    std::cout<<"Real reception route + volunteer NPC: class "<<int(job)<<" tick "<<w->tick_count()<<", instance "<<s.instance<<", NPC "<<s.opponent<<std::endl;
    auto prior_opponent=w->arena_rating(s.opponent);
    return {std::move(w),hero,s.opponent_ref,s.instance,s.opponent,projection,s.ladder,prior_opponent};
}
void queries(const World&w,volatile uint64_t& checksum){
    checksum+=w.terrain().bytes().size()+w.terrain().interiors().size();
    for(auto&v:w.fight_units())checksum+=v.ref.id+uint64_t(v.hp);
    checksum+=w.arena_status().ladder.elo;
}
void input(World&w,const Base&b,uint32_t seed,int step){
    if(w.combat_space(w.player())!=b.space||w.player().hp<=0)return;
    const auto job=w.player().job;
    SkillId attack=job==Job::warrior?101:job==Job::ranger?201:301;
    if(step==0){
        Ref outside{};
        for(auto&v:w.fight_units())if(v.alive&&v.space==0&&v.ref.kind==Kind::creature){outside=v.ref;break;}
        assert(outside&&w.submit_combat(w.player(),CommandKind::Cast,outside,attack)==SubmitCode::queued);
        return;
    }
    // A fifth of scenarios let the real NPC win without fabricated timer results.
    if(seed%5==0)return;
    auto snap=w.fight_view(b.hero);
    auto all=w.fight_units();auto*target=get(all,b.opponent);
    if(!target||!target->alive)return;
    if(!snap.auto_target&&w.combat_los(b.space,w.player().pos,target->pos)){
        if(w.select_at(target->pos))w.toggle_auto();
    }
    if(snap.auto_target&&!snap.cast.active&&step%int(5+seed%9)==0){
        if(seed%4==0&&job!=Job::ranger)attack=job==Job::warrior?102:302;
        w.cast_skill(attack);
    }
}
struct GateOutcome {int wins=0,losses=0,draws=0,hits=0,cross_rejects=0,death=0;uint64_t ticks=0;};
GateOutcome play(const Base&base,uint32_t seed){
    World a=*base.world,b=*base.world;
    GateOutcome out;std::set<Ref> dead;volatile uint64_t checksum=0;
    for(int step=0;step<1800&&a.combat_space(a.player())==base.space;step++){
        input(a,base,seed,step);input(b,base,seed,step);queries(b,checksum);
        a.tick();b.tick();
        auto av=a.fight_units(),bv=b.fight_units();
        assert(av.size()==bv.size()&&a.fight_events().size()==b.fight_events().size());
        for(size_t i=0;i<av.size();i++){
            auto&x=av[i];auto&y=bv[i];
            assert(x.ref==y.ref&&x.hp==y.hp&&x.resource==y.resource&&x.space==y.space&&x.pos.x==y.pos.x&&x.pos.y==y.pos.y);
            assert(x.hp>=0&&x.hp<=x.max_hp&&x.resource>=0&&x.resource<=x.max_resource);
        }
        for(size_t i=0;i<a.fight_events().size();i++){
            auto&e=a.fight_events()[i],&f=b.fight_events()[i];
            assert(e.id==f.id&&e.kind==f.kind&&e.source==f.source&&e.target==f.target&&e.amount==f.amount&&e.ability==f.ability);
            if(e.kind==EventKind::rejected&&e.source==base.hero&&e.reason==RejectReason::wrong_space)++out.cross_rejects;
            if(e.kind==EventKind::hit&&(e.source==base.hero||e.source==base.opponent)){
                assert(e.target==base.hero||e.target==base.opponent);
                if(e.amount>0)++out.hits;
            }
            if(e.kind==EventKind::death){
                assert(dead.insert(e.target).second);
                if(e.target==base.hero||e.target==base.opponent)++out.death;
            }
        }
        ++out.ticks;
    }
    auto s=a.arena_status(),t=b.arena_status();
    assert(a.combat_space(a.player())==0&&b.combat_space(b.player())==0&&a.arena_returns().empty()&&b.arena_returns().empty());
    assert(s.result.outcome==t.result.outcome&&s.ladder.elo==t.ladder.elo&&s.ladder.wins==t.ladder.wins&&s.ladder.losses==t.ladder.losses&&s.ladder.draws==t.ladder.draws);
    assert(s.ladder.wins+s.ladder.losses+s.ladder.draws==base.prior_player.wins+base.prior_player.losses+base.prior_player.draws+1&&s.result.outcome!=arena::Outcome::aborted);
    assert(out.cross_rejects==1&&out.hits>0&&out.death>=1&&out.death<=2);
    assert(distance(a.player().pos,base.original.pos)<.025&&a.player().hp==base.original.hp&&a.player().energy==base.original.energy);
    assert(a.player().xp==base.original.xp&&a.player().level==base.original.level&&a.player().gold==base.original.gold);
    const auto opp=a.arena_rating(base.opponent_owner);
    assert(s.ladder.elo+opp.elo==base.prior_player.elo+base.prior_opponent.elo&&opp.wins+opp.losses+opp.draws==base.prior_opponent.wins+base.prior_opponent.losses+base.prior_opponent.draws+1);
    assert(a.encounter_checkpoint()==b.encounter_checkpoint()&&a.shared_checkpoint()==b.shared_checkpoint()&&a.arena_checkpoint()==b.arena_checkpoint()&&
         items::encode(a.gear())==items::encode(b.gear())&&a.service_checkpoint()==b.service_checkpoint());
    out.wins=int(s.ladder.wins-base.prior_player.wins);out.losses=int(s.ladder.losses-base.prior_player.losses);out.draws=int(s.ladder.draws-base.prior_player.draws);
    return out;
}
}
int main(int argc,char**argv){
    int n=argc>1?std::stoi(argv[1]):500;assert(n>0&&n<=1000);
    std::vector<Base>bases;for(int job=0;job<3;job++){auto b=prepare(Job(job));if(b.world)bases.push_back(std::move(b));}
    assert(!bases.empty());std::cout<<bases.size()<<" actual baseline matches from three attempted classes."<<std::endl;
    GateOutcome total;
    auto start=std::chrono::steady_clock::now();
    for(int seed=1;seed<=n;seed++){
        auto o=play(bases[size_t(seed)%bases.size()],uint32_t(seed));
        total.wins+=o.wins;total.losses+=o.losses;total.draws+=o.draws;total.hits+=o.hits;
        total.ticks+=o.ticks;total.cross_rejects+=o.cross_rejects;total.death+=o.death;
        if(seed%50==0)std::cout<<"Arena World "<<seed<<"/"<<n<<" paired exact, W/L/D "<<total.wins<<"/"<<total.losses<<"/"<<total.draws<<std::endl;
    }
    auto elapsed=std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count();
    std::cout<<"Arena World gate: "<<n<<" paired real matches, W/L/D "<<total.wins<<"/"<<total.losses<<"/"<<total.draws
      <<", "<<total.hits<<" opponent hits, "<<total.death<<" unique KO events, "<<total.cross_rejects<<" cross-space rejects, "
      <<total.ticks<<" primary ticks, exact Elo neutral return/no XP & snapshots; "<<elapsed<<"s. Native visibility on/off, no manual UI claim.\n";
}
