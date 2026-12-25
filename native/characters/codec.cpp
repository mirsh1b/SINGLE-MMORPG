#include "roster.hpp"
#include <charconv>
#include <iomanip>
#include <limits>
#include <locale>
#include <sstream>
namespace mmo::characters {
namespace {
class Reader{
    std::istringstream input;
public:
    explicit Reader(std::string_view s):input(std::string(s)){input.imbue(std::locale::classic());}
    bool word(std::string_view exp){std::string s;return bool(input>>s)&&s==exp;}
    bool integer(int&out){
        std::string s;if(!(input>>s)||s.empty()||s.size()>12)return false;
        auto r=std::from_chars(s.data(),s.data()+s.size(),out);
        return r.ec==std::errc{}&&r.ptr==s.data()+s.size();
    }
    bool real(double&out){return bool(input>>out);}
    bool name(std::string&out){
        input>>std::ws;if(input.peek()!='"')return false;
        return bool(input>>std::quoted(out))&&valid_name(out);
    }
    bool done(){input>>std::ws;return input.eof();}
};
}
std::string encode(const Roster&r){
    if(!valid(r))return {};
    std::ostringstream s;s.imbue(std::locale::classic());
    s<<"SINGLE_ROSTER 2\nACTIVE "<<r.active<<"\n";
    s<<std::setprecision(std::numeric_limits<double>::max_digits10);
    for(size_t i=0;i<slot_count;++i){
        const auto&a=r.slots[i];
        s<<"SLOT "<<i<<' '<<int(a.occupied);
        if(a.occupied){
            s<<' '<<std::quoted(a.name)<<' '<<int(a.job)<<' '<<a.level<<' '<<a.xp<<' '<<a.gold<<' '
             <<a.hp<<' '<<a.energy<<' '<<a.goods<<' '<<a.gear_hp<<' '<<a.gear_mp<<' '<<int(bool(a.pos));
            if(a.pos)s<<' '<<a.pos->x<<' '<<a.pos->y;
        }
        s<<'\n';
    }
    s<<"END\n";return s.str();
}
bool decode(std::string_view blob,Roster&out){
    if(blob.empty()){out=Roster{};return true;}
    if(blob.size()>8192)return false;
    Reader r(blob);Roster next;int version=0;
    if(!r.word("SINGLE_ROSTER")||!r.integer(version)||(version!=1&&version!=2)||
       !r.word("ACTIVE")||!r.integer(next.active))return false;
    std::array<bool,slot_count> seen{};
    for(size_t i=0;i<slot_count;++i){
        int idx=0,occ=0;
        if(!r.word("SLOT")||!r.integer(idx)||idx<0||idx>=int(slot_count)||
           seen[size_t(idx)]||!r.integer(occ)||(occ!=0&&occ!=1))return false;
        seen[size_t(idx)]=true;Slot&a=next.slots[size_t(idx)];a.occupied=occ!=0;
        if(a.occupied){
            int job=0,position=0;
            if(!r.name(a.name)||!r.integer(job)||job<0||job>3||!r.integer(a.level)||
               !r.integer(a.xp)||!r.integer(a.gold)||!r.integer(a.hp)||!r.integer(a.energy)||
               !r.integer(a.goods)||(version==2&&(!r.integer(a.gear_hp)||!r.integer(a.gear_mp)))||!r.integer(position)||(position!=0&&position!=1))return false;
            a.job=Job(job);
            if(position){
                Vec p;if(!r.real(p.x)||!r.real(p.y))return false;a.pos=p;
            }
        }
    }
    if(!r.word("END")||!r.done()||!valid(next))return false;
    out=std::move(next);return true;
}
}
