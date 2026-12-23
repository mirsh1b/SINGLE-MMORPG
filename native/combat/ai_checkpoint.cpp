#include "ai_checkpoint.hpp"
#include <charconv>
#include <limits>
#include <set>
#include <sstream>
namespace mmo::combat::ai {
namespace {
constexpr size_t max_brains=10000,max_threat=64,max_bytes=32u*1024u*1024u;
bool valid_ref(Ref r,bool empty){
    int k=int(r.kind);
    return k>=1&&k<=3&&((r.id&&r.life)||(empty&&!r.id&&!r.life&&k==1));
}
bool point_ok(Point p){return p.x>=-1000000&&p.x<=1000000&&p.y>=-1000000&&p.y<=1000000;}
bool valid(Ref key,const Brain&b){
    if(!valid_ref(key,false)||!valid_ref(b.owner,true)||(b.owner&&b.owner!=key)||
       !valid_ref(b.target,true)||!valid_ref(b.assist_leader,true)||
       int(b.phase)>int(Phase::peaceful)||!b.next_serial||!point_ok(b.last_position)||
       !point_ok(b.planned_goal)||b.threat.size()>max_threat)return false;
    std::set<Ref> seen;
    for(const auto&t:b.threat)if(!valid_ref(t.actor,false)||t.value<=0||
        t.value>INT32_MAX||!seen.insert(t.actor).second)return false;
    return true;
}
void put_ref(std::ostream& out,Ref r){out<<int(r.kind)<<' '<<r.id<<' '<<r.life<<' ';}
struct Reader {
    std::string_view input;size_t at=0;
    void whitespace(){while(at<input.size()&&(input[at]==' '||input[at]=='\n'||input[at]=='\r'||input[at]=='\t'))++at;}
    std::string_view token(){whitespace();size_t start=at;
        while(at<input.size()&&input[at]!=' '&&input[at]!='\n'&&input[at]!='\r'&&input[at]!='\t')++at;
        return input.substr(start,at-start);}
    template<class T>bool number(T& out){
        auto t=token();if(t.empty()||t.size()>21||t.front()=='+')return false;
        auto [end,error]=std::from_chars(t.data(),t.data()+t.size(),out);
        return error==std::errc{}&&end==t.data()+t.size();
    }
    bool ref(Ref&r,bool empty){
        unsigned int k=0;if(!number(k)||k<1||k>3||!number(r.id)||!number(r.life))return false;
        r.kind=Kind(k);return valid_ref(r,empty);
    }
    bool flag(bool&v){unsigned n=0;if(!number(n)||n>1)return false;v=n!=0;return true;}
    bool point(Point&p){return number(p.x)&&number(p.y)&&point_ok(p);}
    bool finished(){whitespace();return at==input.size();}
};
}
std::string encode_brains(const std::map<Ref,Brain>& all){
    if(all.size()>max_brains)return {};
    std::ostringstream out;
    out<<"AI_BRAINS 1 "<<all.size()<<'\n';
    for(auto&[ref,b]:all){
        if(!valid(ref,b))return {};
        put_ref(out,ref);put_ref(out,b.owner);put_ref(out,b.target);put_ref(out,b.assist_leader);
        out<<int(b.phase)<<' '<<b.next_scan<<' '<<b.alert_until<<' '<<b.blocked_since<<' '<<b.next_plan<<' '
           <<b.next_serial<<' '<<b.last_event<<' '<<b.last_motion_check<<' '<<b.last_progress_tick<<' '
           <<b.last_position.x<<' '<<b.last_position.y<<' '<<b.planned_goal.x<<' '<<b.planned_goal.y<<' '
           <<b.had_goal<<' '<<b.guard_used<<' '<<b.recovery_announced<<' '<<b.threat.size()<<'\n';
        for(const auto&t:b.threat){put_ref(out,t.actor);out<<t.value<<' '<<t.last_tick<<'\n';}
    }
    auto encoded=out.str();return encoded.size()<=max_bytes?encoded:std::string{};
}
bool decode_brains(std::string_view blob,std::map<Ref,Brain>& all){
    if(blob.size()>max_bytes)return false;
    Reader r{blob};unsigned version=0;size_t count=0;
    if(r.token()!="AI_BRAINS"||!r.number(version)||version!=1||!r.number(count)||count>max_brains)return false;
    std::map<Ref,Brain> stage;
    for(size_t i=0;i<count;i++){
        Ref key;Brain b;unsigned phase=0;size_t threats=0;
        if(!r.ref(key,false)||!r.ref(b.owner,true)||!r.ref(b.target,true)||!r.ref(b.assist_leader,true)||
           !r.number(phase)||phase>unsigned(Phase::peaceful)||
           !r.number(b.next_scan)||!r.number(b.alert_until)||!r.number(b.blocked_since)||!r.number(b.next_plan)||
           !r.number(b.next_serial)||!r.number(b.last_event)||!r.number(b.last_motion_check)||!r.number(b.last_progress_tick)||
           !r.point(b.last_position)||!r.point(b.planned_goal)||
           !r.flag(b.had_goal)||!r.flag(b.guard_used)||!r.flag(b.recovery_announced)||
           !r.number(threats)||threats>max_threat)return false;
        b.phase=Phase(phase);b.threat.reserve(threats);
        for(size_t n=0;n<threats;n++){
            Threat t;if(!r.ref(t.actor,false)||!r.number(t.value)||!r.number(t.last_tick))return false;
            b.threat.push_back(t);
        }
        if(!valid(key,b)||!stage.emplace(key,std::move(b)).second)return false;
    }
    if(!r.finished())return false;
    all.swap(stage);return true;
}
}
