#include "../combat/classes.hpp"
#include "roster.hpp"
#include <cmath>
#include <set>
#include <utility>
namespace mmo::characters {
namespace {
bool rune(std::string_view s,size_t&i,uint32_t&cp){
    if(i>=s.size())return false;
    auto b=static_cast<uint8_t>(s[i++]);
    if(b<0x80){cp=b;return true;}
    // Our approved alphabets contain only ASCII or two-byte Cyrillic.
    if(b<0xc2||b>0xdf||i>=s.size())return false;
    auto c=static_cast<uint8_t>(s[i++]);if((c&0xc0)!=0x80)return false;
    cp=((b&31u)<<6)|(c&63u);return true;
}
bool letter(uint32_t c){return (c>='a'&&c<='z')||(c>='A'&&c<='Z')||
    (c>=0x410&&c<=0x44f)||c==0x401||c==0x451;}
bool numeric(uint32_t c){return c>='0'&&c<='9';}
bool separator(uint32_t c){return c==' '||c=='-';}
uint32_t fold(uint32_t c){
    if((c>='A'&&c<='Z')||(c>=0x410&&c<=0x42f))return c+32;
    return c==0x401?0x451:c;
}
void append(std::string&out,uint32_t cp){
    if(cp<0x80)out.push_back(char(cp));else{
        out.push_back(char(0xc0|(cp>>6)));out.push_back(char(0x80|(cp&63)));
    }
}
bool reserved(std::string_view s){
    if(s=="con"||s=="prn"||s=="aux"||s=="nul")return true;
    return s.size()==4&&(s.substr(0,3)=="com"||s.substr(0,3)=="lpt")&&s[3]>='1'&&s[3]<='9';
}
bool job_ok(Job j){return int(j)>=0&&int(j)<=2;}
bool position_ok(Vec p){return std::isfinite(p.x)&&std::isfinite(p.y)&&p.x>=0&&p.x<FW&&p.y>=0&&p.y<FH;}
bool in_range(int i){return i>=0&&i<int(slot_count);}
}
std::string normalized_name(std::string_view s){
    if(s.empty()||s.size()>40)return {};
    std::string out;size_t i=0,count=0;uint32_t cp=0;bool prev_sep=true;
    while(i<s.size()){
        if(!rune(s,i,cp)||++count>20)return {};
        bool sep=separator(cp);
        if((!letter(cp)&&!numeric(cp)&&!sep)||(sep&&prev_sep))return {};
        append(out,fold(cp));prev_sep=sep;
    }
    if(prev_sep||reserved(out))return {};
    return out;
}
bool valid_name(std::string_view s){return !normalized_name(s).empty();}
bool valid_slot(const Slot&s){
    if(!s.occupied)return s.name.empty()&&!s.pos;
    if(!valid_name(s.name)||!job_ok(s.job)||s.level<1||s.level>100||
        s.xp<0||(s.level==100?s.xp>=6000:s.xp>=combat::xp_to_next(s.level))||s.gold<0||s.goods<0||s.goods>12||
        (s.pos&&!position_ok(*s.pos)))return false;
    auto cap=stats(s.job,s.level);
    return s.gear_hp>=0&&s.gear_hp<=1500&&s.gear_mp>=0&&s.gear_mp<=1500&&s.hp>=0&&s.hp<=cap.hp+s.gear_hp&&s.energy>=0&&s.energy<=cap.energy+s.gear_mp;
}
bool valid(const Roster&r){
    std::set<std::string> names;
    bool any=false;
    for(const auto&s:r.slots){
        if(!valid_slot(s))return false;
        if(s.occupied){any=true;if(!names.insert(normalized_name(s.name)).second)return false;}
    }
    return any?(in_range(r.active)&&r.slots[size_t(r.active)].occupied):r.active==-1;
}
bool Roster::create(int slot,std::string_view name,Job job){
    if(!in_range(slot)||slots[size_t(slot)].occupied||!job_ok(job)||!valid_name(name))return false;
    auto key=normalized_name(name);
    for(const auto&s:slots)if(s.occupied&&normalized_name(s.name)==key)return false;
    Slot next;next.name=std::string(name);next.job=job;next.occupied=true;
    auto cap=stats(job,1);next.hp=cap.hp;next.energy=cap.energy;
    slots[size_t(slot)]=std::move(next);if(active<0)active=slot;return true;
}
bool Roster::select(int slot){
    if(!in_range(slot)||!slots[size_t(slot)].occupied)return false;
    active=slot;return true;
}
const Slot* Roster::current()const{
    return in_range(active)&&slots[size_t(active)].occupied?&slots[size_t(active)]:nullptr;
}
bool Roster::capture(const Actor&a){
    if(a.id!=1||!current())return false;
    Slot next=*current();
    next.gear_hp=a.equipment.hp;next.gear_mp=a.equipment.mp;
    next.job=a.job;next.level=a.level;next.xp=a.xp;next.gold=a.gold;next.hp=a.hp;
    next.energy=a.energy;next.goods=a.goods;next.pos=a.pos;
    if(!valid_slot(next))return false;
    slots[size_t(active)]=std::move(next);return true;
}
bool Roster::restore(Actor&a,const Terrain&t)const{
    const Slot*s=current();
    if(a.id!=1||!s||!valid_slot(*s)||(s->pos&&!t.clear(*s->pos)))return false;
    a.job=s->job;a.level=s->level;a.xp=a.level==100?0:s->xp;a.gold=s->gold;a.hp=s->hp;a.energy=s->energy;a.goods=s->goods;
    if(s->pos)a.pos=*s->pos;
    a.velocity={};a.direction=0;a.intent=Intent::idle;a.target=-1;a.cursor=0;a.way.clear();
    a.next_plan=0;a.next_action=0;a.swift_until=0;a.ready_at=0;a.actions=0;
    return true;
}
}
