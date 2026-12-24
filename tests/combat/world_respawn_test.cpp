#include "../../native/core/world.hpp"
#include "../../native/combat/respawn_policy.hpp"
#include "../../native/items/ledger.hpp"
#include <algorithm>
#include <cassert>
#include <iostream>
#include <sstream>
using namespace mmo;
using namespace combat;
struct LifeStatus {uint32_t generation=0;uint64_t due=0;int hp=0;};
LifeStatus read_life(const World&w,uint32_t wanted){
    std::istringstream s(w.encounter_checkpoint());std::string word;unsigned version;uint32_t seed;uint64_t tick;size_t n;
    s>>word>>version>>word>>seed>>word>>tick>>word>>n;assert(word=="LIVES");
    for(size_t i=0;i<n;++i){int kind,hp,res;uint32_t id,generation,space;uint64_t due,serial;double x,y;
        s>>kind>>id>>generation>>space>>due>>serial>>hp>>res>>x>>y;
        if(kind==3&&id==wanted)return {generation,due,hp};}
    assert(false);return {};
}
constexpr uint32_t wanted=25518914; // canonical genuine level-three wolf at seed52
uint64_t kill(World&w,bool group){
    assert(w.use_profile(0,Job::warrior));
    auto at=std::find_if(w.wildlife().living().begin(),w.wildlife().living().end(),[](auto&c){return c.id==wanted;});
    assert(at!=w.wildlife().living().end());
    Ref target{Kind::creature,at->id,1};Vec center=at->pos;
    std::vector<Vec> adjacent;
    for(int r=1;r<=2;++r)for(int dy=-r;dy<=r;++dy)for(int dx=-r;dx<=r;++dx)
        if(std::max(std::abs(dx),std::abs(dy))==r&&w.terrain().clear(center+Vec{double(dx),double(dy)}))
            adjacent.push_back(center+Vec{double(dx),double(dy)});
    assert(adjacent.size()>=4);w.player().pos=adjacent[0];w.player().velocity={};
    assert(w.select_at(center));assert(w.toggle_auto());assert(w.cast_skill(101));
    if(group)for(int i=4;i<=6;++i){
        auto&a=const_cast<Actor&>(w.people()[i]);a.pos=adjacent[i-3];a.velocity={};a.way.clear();a.cursor=0;a.target=-1;
        assert(w.submit_combat(a,CommandKind::Select,target)==SubmitCode::queued);
        assert(w.submit_combat(a,CommandKind::AutoOn,target)==SubmitCode::queued);
        assert(w.submit_combat(a,CommandKind::Cast,target,a.job==Job::warrior?101:a.job==Job::ranger?201:301)==SubmitCode::queued);
    }
    for(int i=0;i<200;++i){
        w.tick();
        for(auto&e:w.fight_events())if(e.kind==EventKind::death&&e.target==target)return w.tick_count();
    }
    assert(false);return 0;
}
int main(){
    World solo(0,52,false);auto s_tick=kill(solo,false);auto solo_life=read_life(solo,wanted);
    assert(solo_life.hp==0&&solo_life.generation==1&&solo_life.due>s_tick);
    auto base=unsigned(solo_life.due-s_tick);
    World group(8,52,false);auto g_tick=kill(group,true);auto g=read_life(group,wanted);
    assert(g.hp==0&&g.generation==1&&g.due>g_tick&&g.due-g_tick<base);
    auto delay=unsigned(g.due-g_tick);unsigned matched=0;
    for(unsigned n=2;n<=8;++n)if(ai::adaptive_respawn_ticks(base,n)==delay)matched=n;
    assert(matched>=2);
    // Physically walk away after the actual fight. The due timestamp was
    // committed on death and cannot be shortened/restarted by the departure.
    assert(group.go_to(local(105,96)));
    for(unsigned i=0;i<std::min(40u,delay/3);++i){group.tick();auto st=read_life(group,wanted);assert(st.hp==0&&st.generation==1&&st.due==g.due);}
    auto world=group.shared_checkpoint(),fight=group.encounter_checkpoint(),gear=items::encode(group.gear());
    auto market=group.market_checkpoint(),services=group.service_checkpoint(),arena=group.arena_checkpoint();
    World resumed(8,52,false);
    assert(resumed.restore_items(gear)&&resumed.use_profile(0,group.player().job));
    assert(resumed.restore_arena(arena,false));
    resumed.player()=group.player();
    assert(resumed.restore_shared(world)&&resumed.restore_services(services)&&resumed.restore_encounter(fight)&&resumed.restore_market(market));
    auto restored=read_life(resumed,wanted);assert(restored.generation==1&&restored.hp==0&&restored.due==g.due);
    // No earlier respawn after loading; generation changes exactly once on
    // the committed due tick unless genuinely occupied home delays spawning.
    uint64_t born=0;for(;resumed.tick_count()<g.due+60;){
        resumed.tick();auto st=read_life(resumed,wanted);
        if(resumed.tick_count()<g.due)assert(st.generation==1&&st.hp==0&&st.due==g.due);
        if(st.generation==2){assert(st.hp>0&&resumed.tick_count()>=g.due);born=resumed.tick_count();break;}
    }
    assert(born);
    std::cout<<"PASS real native death: solo base "<<base<<" ticks; group "<<matched<<" actual engaged grinders -> "<<delay
             <<" ticks; death+committed due "<<g.due<<"; leave/mid-timer restore identical; generation2 born "<<born<<"\n";
}
