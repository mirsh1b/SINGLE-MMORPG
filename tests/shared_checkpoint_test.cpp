#include "../native/core/world.hpp"
#include <cassert>
#include <chrono>
#include <iostream>
#include <sstream>
#include <vector>
#include <string>
using namespace mmo;
namespace {
std::string change_field(const std::string&source,const std::string&prefix,size_t index,const std::string&value){
    std::istringstream input(source);std::ostringstream out;
    std::string line;bool changed=false;
    while(std::getline(input,line)){
        if(!changed&&line.rfind(prefix,0)==0){
            std::istringstream fields(line);std::vector<std::string> tokens;std::string token;
            while(fields>>token)tokens.push_back(token);
            assert(index<tokens.size());tokens[index]=value;
            for(const auto&t:tokens)out<<t<<' ';
            out<<'\n';changed=true;
        }else out<<line<<'\n';
    }
    assert(changed);return out.str();
}
void same_player(const Actor&a,const Actor&b){
    assert(a.id==b.id&&a.job==b.job&&a.pos.x==b.pos.x&&a.pos.y==b.pos.y&&
           a.velocity.x==b.velocity.x&&a.velocity.y==b.velocity.y&&a.direction==b.direction&&
           a.level==b.level&&a.xp==b.xp&&a.hp==b.hp&&a.energy==b.energy&&a.gold==b.gold&&
           a.goods==b.goods&&a.actions==b.actions&&a.intent==b.intent&&a.ready_at==b.ready_at&&
           a.swift_until==b.swift_until&&a.cursor==b.cursor&&a.way.size()==b.way.size());
    for(size_t i=0;i<a.way.size();i++)assert(distance(a.way[i],b.way[i])==0);
}
}
int main(){
    World source(8,52),target(8,52);
    // Different current roster slot: preserve its own job, energy, position,
    // route and inventory when shared simulation is loaded.
    target.select(Job::mage);assert(target.player_technique());
    assert(target.go_to(local(105,96)));
    for(int k=0;k<8;k++)target.tick();
    const auto player=target.people()[0];
    for(int tick=0;tick<2800;tick++){
        source.tick();
        if(tick==0||tick==19||tick==99||tick==499||tick==1399||tick==2799){
            auto blob=source.shared_checkpoint();
            assert(target.restore_shared(blob));
            assert(target.shared_checkpoint()==blob);
            same_player(player,target.people()[0]);
        }
    }
    auto blob=source.shared_checkpoint();
    const auto& pop=source.wildlife();
    assert(pop.living().size()==57&&source.people().size()==9);
    int actions=0,moves=0;
    for(size_t i=1;i<source.people().size();i++)actions+=source.people()[i].actions;
    for(const auto&c:pop.living())moves+=int(c.moves);
    assert(actions>0&&moves>0);
    std::cout<<"Roundtrip at six different ticks: 8 NPCs, 57 creatures, "<<actions<<" NPC actions, "<<moves<<" creature moves, bytes="<<blob.size()<<"\n";

    // Absent, invalid version, malformed, tampered numeric/identity/size,
    // missing records, and trailing data must all preserve the loaded world.
    std::vector<std::string> bad{
        "",change_field(blob,"SINGLE_SHARED",1,"99"),
        change_field(blob,"SEED",1,"53"),
        change_field(blob,"TICK",1,"-1"),
        change_field(blob,"NPCS",1,"2000"),
        change_field(blob,"NPC ",1,"1"),
        change_field(blob,"NPC ",3,"nan"),
        change_field(blob,"NPC ",8,"2147483647"),
        change_field(blob,"NPC ",12,"-3"),
        change_field(blob,"NPC ",22,"9"),
        change_field(blob,"NPC ",24,"7777"),
        change_field(blob,"NPC ",28,"999999999"),
        change_field(blob,"FOES",1,"56"),
        change_field(blob,"FOE ",1,"1"),
        change_field(blob,"FOE ",6,"999.5"),
        change_field(blob,"FOE ",8,"inf"),
        change_field(blob,"FOE ",14,"7"),
        blob.substr(0,blob.size()/2),
        blob+"TRAILER\n"};
    auto before=target.shared_checkpoint();
    for(const auto& malformed:bad){
        assert(!target.restore_shared(malformed));
        assert(target.shared_checkpoint()==before);
        same_player(player,target.people()[0]);
    }
    World wrong_seed(8,53),wrong_count(7,52);
    auto wrong_before=wrong_seed.shared_checkpoint();
    assert(!wrong_seed.restore_shared(blob)&&wrong_seed.shared_checkpoint()==wrong_before);
    wrong_before=wrong_count.shared_checkpoint();
    assert(!wrong_count.restore_shared(blob)&&wrong_count.shared_checkpoint()==wrong_before);
    std::cout<<bad.size()+2<<" corrupt/unsupported/mismatched payloads rejected atomically\n";

    // Continue after selecting a different existing character slot. Shared
    // state, schedules, routes and movement remain deterministic tick-for-tick.
    World resume(8,52);assert(resume.restore_shared(blob));
    assert(resume.restore_services(source.service_checkpoint())); assert(resume.restore_encounter(source.encounter_checkpoint()));
    resume.select(Job::ranger);
    for(int tick=0;tick<2000;tick++){
        source.tick();resume.tick();
        if(tick%100==99)assert(source.shared_checkpoint()==resume.shared_checkpoint());
    }
    assert(source.tick_count()==4800&&resume.tick_count()==4800);
    std::cout<<"2000 resumed ticks exact checkpoint equality, player classes intentionally different\n";

    // Cross a real shift boundary, including the staff waiting/work state.
    World duty(8,52);
    bool active_rest=false;
    for(int tick=0;tick<35990;tick++){
        duty.tick();
        if(!active_rest){
            for(size_t i=1;i<duty.people().size();i++)if(duty.ledger().account(duty.people()[i].id).rest_station){
                World rest_twin(8,52);
                assert(rest_twin.restore_shared(duty.shared_checkpoint()));
                assert(rest_twin.restore_services(duty.service_checkpoint())); assert(rest_twin.restore_encounter(duty.encounter_checkpoint()));
                assert(rest_twin.shared_checkpoint()==duty.shared_checkpoint());
                active_rest=true;break;
            }
        }
    }
    assert(duty.people()[1].work_station==1001&&duty.people()[2].work_station==1003);
    World after_close(8,52);
    assert(after_close.restore_shared(duty.shared_checkpoint()));
    assert(after_close.restore_services(duty.service_checkpoint())); assert(after_close.restore_encounter(duty.encounter_checkpoint()));
    for(int i=0;i<30;i++){duty.tick();after_close.tick();}
    assert(duty.people()[2].work_station==0&&after_close.shared_checkpoint()==duty.shared_checkpoint());
    std::cout<<"Staff closing boundary tick 36000 deterministic; active NPC rest roundtrip "<<(active_rest?"observed":"not observed in this run")<<"\n";

    // Benchmark-size state only, no graphics or gameplay performance claim:
    // verify capacity up to 1999 independent NPCs, in the same geography.
    World large(1999,52),large_twin(1999,52);
    for(int i=0;i<5;i++)large.tick();
    auto start=std::chrono::steady_clock::now();
    auto large_blob=large.shared_checkpoint();
    assert(large_twin.restore_shared(large_blob));
    assert(large_twin.shared_checkpoint()==large_blob);
    auto ms=std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now()-start).count();
    std::cout<<"1999 NPC checkpoint roundtrip "<<large_blob.size()<<" bytes, encode+restore+compare "<<ms<<"ms (test host only)\n";
}
