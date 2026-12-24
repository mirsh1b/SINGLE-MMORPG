#include "../../native/core/world.hpp"
#include "../../native/combat/personality.hpp"
#include <algorithm>
#include <cassert>
#include <chrono>
#include <iostream>
#include <iomanip>
#include <set>
#include <vector>
#include <fstream>
#include <sys/resource.h>
using namespace mmo;
using namespace mmo::combat;
using Clock=std::chrono::steady_clock;
int main(int argc,char**argv){
    int population=argc>1?std::stoi(argv[1]):8;
    int ticks=argc>2?std::stoi(argv[2]):1000;assert(population>0&&population<=1999&&ticks>0&&ticks<=100000);
    std::string prefix=argc>3?argv[3]:"tier";
    auto begin=Clock::now();
    World w(population,52,true);w.select(Job::warrior);assert(w.use_profile(0,Job::warrior));
    double startup=std::chrono::duration<double>(Clock::now()-begin).count();
    assert(w.people().size()==size_t(population+1)&&w.wildlife().living().size()==633);
    std::set<uint64_t> personalities;
    std::set<std::pair<int,int>> positions;
    std::array<std::array<int,4>,8> hist{};
    for(size_t i=1;i<w.people().size();i++){
        auto&a=w.people()[i];assert(a.id==i+1&&a.level==1&&a.xp==0);
        auto p=ai::personality(w.seed(),a.id);assert(personalities.insert(p.key).second);
        positions.insert({int(a.pos.x*100),int(a.pos.y*100)});
        const uint8_t values[]={p.bravery,p.greed,p.caution,p.sociability,p.farming,p.trade,p.exploring,p.tavern};
        for(int j=0;j<8;j++)hist[j][std::min(3,int(values[j])/25)]++;
    }
    std::cout<<"REAL population: "<<w.people().size()-1<<" NPC + hero + "<<w.wildlife().living().size()<<" creatures, all L1, "
       <<personalities.size()<<" unique personality keys, "<<positions.size()<<" distinct initial NPC positions (six starter villages), startup "<<startup<<"s."<<std::endl;
    for(size_t j=0;j<hist.size();j++)std::cout<<"trait "<<j<<" quartiles "<<hist[j][0]<<"/"<<hist[j][1]<<"/"<<hist[j][2]<<"/"<<hist[j][3]<<"\n";
    std::vector<double> samples;samples.reserve(ticks);
    std::set<Ref> deaths;std::set<uint32_t> combat_npc;
    uint64_t hits=0,casts=0,mobs_dead=0,npcs_dead=0;
    for(int t=0;t<ticks;t++){
        auto start=Clock::now();w.tick();
        samples.push_back(std::chrono::duration<double,std::milli>(Clock::now()-start).count());
        for(auto&e:w.fight_events()){
            if(e.kind==EventKind::hit&&e.amount>0){++hits;if(e.source.kind==Kind::npc)combat_npc.insert(e.source.id);}
            if(e.kind==EventKind::cast_start)++casts;
            if(e.kind==EventKind::death){assert(deaths.insert(e.target).second);if(e.target.kind==Kind::creature)++mobs_dead;else ++npcs_dead;}
        }
        if((t+1)%100==0)std::cerr<<population<<" NPC actual ticks "<<t+1<<"/"<<ticks<<", last "<<samples.back()<<"ms, hits "<<hits<<std::endl;
        if(t%100==0)for(auto&f:w.fight_units()){
            assert(f.hp>=0&&f.hp<=f.max_hp&&f.resource>=0&&f.resource<=f.max_resource);
            if(f.space==0)assert(w.terrain().clear(f.pos));
        }
    }
    double sum=0;int slow100=0,slow1000=0;
    for(double ms:samples){sum+=ms;slow100+=ms>100;slow1000+=ms>1000;}
    std::sort(samples.begin(),samples.end());
    auto q=[&](double v){return samples[size_t((samples.size()-1)*v)];};
    rusage usage{};getrusage(RUSAGE_SELF,&usage);
    std::cout<<population<<" NPC actual "<<ticks<<" ticks (native -O2 uninstrumented): p50 "<<q(.50)<<"ms p95 "<<q(.95)<<" p99 "<<q(.99)<<" max "<<samples.back()
      <<" mean "<<sum/ticks<<" >100ms "<<slow100<<" >1s "<<slow1000<<" sum "<<sum/1000<<"s peak RSS "<<usage.ru_maxrss<<" KiB.\n";
    int levelups=0,actors_acted=0;int64_t xp=0,actions=0;
    for(size_t i=1;i<w.people().size();i++){auto&a=w.people()[i];levelups+=a.level>1;actors_acted+=a.actions>0;actions+=a.actions;xp+=a.xp;}
    std::cout<<"Actual "<<hits<<" positive hits, "<<casts<<" casts, "<<combat_npc.size()<<" NPC dealt damage; creature/NPC deaths "<<mobs_dead<<"/"<<npcs_dead
      <<", NPCs with actions "<<actors_acted<<", action total "<<actions<<", levelups "<<levelups<<", XP "<<xp<<".\n";
    unsigned active=0,sold=0,claimed=0,partial=0,changed_gold=0;uint64_t total_gold=0;
    for(const auto&[id,l]:w.market().listings()){
        active+=l.state==items::ListingState::active;sold+=l.state==items::ListingState::sold;
        claimed+=l.state==items::ListingState::claimed;
        partial+=l.remaining<l.original_qty;
    }
    for(auto&a:w.people())if(a.id!=1){changed_gold+=a.gold!=10;assert(a.gold>=0);total_gold+=a.gold;}
    std::cout<<"Actual market listings "<<w.market().listings().size()<<", active="<<active<<", sold="<<sold<<", claimed="<<claimed<<", any purchased="<<partial<<", NPC purses changed="<<changed_gold<<", total NPC gold="<<total_gold<<".\n";
    assert(w.gear().valid()&&w.market().valid(w.gear()));
    const auto market=w.market_checkpoint();assert(!market.empty());
    auto shared=w.shared_checkpoint(),enc=w.encounter_checkpoint(),svc=w.service_checkpoint(),gear=items::encode(w.gear()),arena=w.arena_checkpoint();
    auto player=w.arena_player_checkpoint();auto projection=w.arena_player_projection();
    auto dump=[&](const char* label,const std::string& data){std::ofstream out(prefix+"-"+label+".txt",std::ios::binary);out<<data;};
    dump("shared",shared);dump("encounter",enc);dump("services",svc);dump("items",gear);dump("arena",arena);dump("market",market);
    World copy(population,52,true);copy.select(Job::warrior);assert(copy.use_profile(0,Job::warrior));
    auto now=Clock::now();
    assert(copy.restore_items(gear)&&copy.restore_arena(arena,true)&&copy.restore_shared(shared));
    copy.player()=projection;assert(copy.restore_arena_player(player));
    assert(copy.restore_services(svc)&&copy.restore_market(market)&&copy.restore_encounter(enc)&&copy.arena_validate_restored());
    assert(copy.shared_checkpoint()==shared&&copy.encounter_checkpoint()==enc&&copy.arena_checkpoint()==arena&&copy.market_checkpoint()==market&&items::encode(copy.gear())==gear);
    std::cout<<population<<" actual save validated exact immediate, "<<shared.size()<<" shared B, "<<enc.size()<<" encounter B, "<<gear.size()<<" item B, "<<market.size()<<" market B, "
      <<std::chrono::duration<double,std::milli>(Clock::now()-now).count()<<"ms restore.\n";
    int exact=0;
    for(int k=0;k<30;k++){
        w.tick();copy.tick();
        if(w.shared_checkpoint()!=copy.shared_checkpoint()||w.encounter_checkpoint()!=copy.encounter_checkpoint()||w.arena_checkpoint()!=copy.arena_checkpoint()||w.market_checkpoint()!=copy.market_checkpoint()||w.service_checkpoint()!=copy.service_checkpoint()||items::encode(w.gear())!=items::encode(copy.gear()))break;
        ++exact;
    }
    std::cout<<"Post reload exact continued ticks "<<exact<<"/30 (if <30, booking or path state mismatch needs separate fix)."<<std::endl;
}
