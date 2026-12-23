#include "../../native/combat/ai_checkpoint.hpp"
#include <cassert>
#include <iostream>
using namespace mmo::combat;
using namespace mmo::combat::ai;
int main(){
    std::map<Ref,Brain> all;
    Ref mob{Kind::creature,900,2},npc{Kind::npc,5,1},player{Kind::player,1,1};
    Brain a;a.owner=mob;a.target=npc;a.assist_leader={Kind::creature,901,3};a.phase=Phase::chase;
    a.next_scan=88;a.alert_until=91;a.blocked_since=82;a.next_plan=100;a.next_serial=33;a.last_event=10002;
    a.last_motion_check=86;a.last_progress_tick=85;a.last_position={-100,200};a.planned_goal={2300,140};
    a.had_goal=true;a.guard_used=true;a.recovery_announced=true;
    a.threat={{npc,301,78},{player,12,72}};all[mob]=a;
    Brain b;b.owner=npc;b.phase=Phase::peaceful;b.target=mob;b.next_serial=500;all[npc]=b;
    auto encoded=encode_brains(all);
    assert(!encoded.empty());std::map<Ref,Brain> restored;
    assert(decode_brains(encoded,restored)&&encode_brains(restored)==encoded);
    auto before=encode_brains(restored);
    assert(!decode_brains(encoded.substr(0,encoded.size()/2),restored)&&encode_brains(restored)==before);
    assert(!decode_brains(encoded+" unexpected",restored)&&encode_brains(restored)==before);
    assert(!decode_brains("AI_BRAINS 1 10001\n",restored));
    assert(!decode_brains("AI_BRAINS 9 0\n",restored));
    assert(!decode_brains("AI_BRAINS 1 -1\n",restored));
    std::string malformed=encoded;
    auto offset=malformed.find("3 900 2");
    assert(offset!=std::string::npos);malformed[offset]='9';
    assert(!decode_brains(malformed,restored)&&encode_brains(restored)==before);
    auto duplicate=all;duplicate[mob].threat.push_back(duplicate[mob].threat.front());
    assert(encode_brains(duplicate).empty());
    auto wrong=all;wrong[mob].owner=npc;assert(encode_brains(wrong).empty());
    assert(decode_brains("AI_BRAINS 1 0\n",restored)&&restored.empty());
    std::cout<<"AI CHECKPOINT PASS: exact typed refs/all timers/positions/flags/threats; invalid and truncated input rejected atomically\n";
}
