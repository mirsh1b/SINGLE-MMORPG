#include "battle_internal.hpp"
#include <charconv>
#include <locale>
#include <sstream>
#include <string_view>

namespace mmo::combat {
using namespace detail;
namespace {
constexpr uint64_t ceiling=std::numeric_limits<uint64_t>::max()-1000000;
constexpr size_t max_bytes=32*1024*1024,max_states=100000;
class Reader {
    std::string_view input_;
    static bool space(char c){return c==' '||c=='\t'||c=='\r'||c=='\n';}
    std::string_view token(){while(!input_.empty()&&space(input_.front()))input_.remove_prefix(1);
        size_t n=0;while(n<input_.size()&&!space(input_[n]))++n;auto s=input_.substr(0,n);input_.remove_prefix(n);return s;}
public:
    explicit Reader(std::string_view v):input_(v){}
    bool word(std::string_view v){return token()==v;}
    template<class T>bool number(T&value){auto s=token();if(s.empty()||s.size()>24)return false;
        T v{};auto end=s.data()+s.size();auto r=std::from_chars(s.data(),end,v);
        if(r.ec!=std::errc{}||r.ptr!=end)return false;
        value=v;return true;}
    bool time(uint64_t&v){return number(v)&&v<=ceiling;}
    bool flag(bool&v){int x;if(!number(x)||x<0||x>1)return false;v=(x!=0);return true;}
    bool ref(Ref&r){
        int kind=0;if(!number(kind)||kind<int(Kind::player)||kind>int(Kind::creature)||!number(r.id)||!number(r.life))return false;
        r.kind=Kind(kind);return (r.id==0&&r.life==0)||valid_ref(r);
    }
    bool done(){return token().empty();}
};
void ref(std::ostream&out,Ref r){out<<int(r.kind)<<' '<<r.id<<' '<<r.life<<' ';}
void fixed(std::ostream& out,const spatial::FixedAim& a){
    out<<"AIM "<<int(a.shape)<<' '<<a.range_centi<<' '<<a.radius_centi<<' '<<a.slope_bp<<' '
       <<int(a.max_targets)<<' '<<a.space<<' '<<a.origin.x<<' '<<a.origin.y<<' '
       <<a.aim.x<<' '<<a.aim.y<<' '<<a.start_tick<<'\n';
}
bool fixed(Reader& r,spatial::FixedAim& a){
    int shape=0,cap=0;
    if(!r.word("AIM")||!r.number(shape)||shape<0||shape>int(spatial::Shape::corridor)||
       !r.number(a.range_centi)||!r.number(a.radius_centi)||!r.number(a.slope_bp)||
       !r.number(cap)||cap<0||cap>64||!r.number(a.space)||
       !r.number(a.origin.x)||!r.number(a.origin.y)||!r.number(a.aim.x)||!r.number(a.aim.y)||
       !r.time(a.start_tick))return false;
    a.shape=spatial::Shape(shape);a.max_targets=uint8_t(cap);
    return bool(a)||a.empty();
}
bool persistent(EffectKind k){return k==EffectKind::guard||k==EffectKind::shield||k==EffectKind::slow||
    k==EffectKind::root||k==EffectKind::vulnerability||k==EffectKind::dot||
    k==EffectKind::stun||k==EffectKind::silence||k==EffectKind::disarm||k==EffectKind::guard_once;}
bool known_ability(SkillId id,const Rules&r){auto*d=r.ability(id);return d&&d->id==id&&valid_ability(*d);}
bool dormant_player(Ref r){return r.kind==Kind::player&&r.id>=1&&r.id<=5&&r.life>0;}
}
std::string Battle::checkpoint()const{
    std::ostringstream out;out.imbue(std::locale::classic());
    out<<"SINGLE_BATTLE 2\nTICK "<<last_tick_<<" NEXT "<<next_event_<<"\nSTATES "<<states_.size()<<'\n';
    for(auto&[r,s]:states_){
        out<<"STATE ";ref(out,r);ref(out,s.selected);ref(out,s.auto_target);
        out<<s.gcd_ready<<' '<<s.auto_ready<<' '<<s.in_combat_until<<' '<<s.last_serial<<' '<<int(s.dead)<<'\n';
        out<<"CAST ";ref(out,s.cast.target);out<<s.cast.ability<<' '<<s.cast.serial<<' '<<s.cast.finish_tick<<' '
           <<s.cast.base_damage<<' '<<int(s.cast.automatic)<<' '<<int(s.cast.active)<<' '<<s.cast.stats_revision<<' '<<s.cast.auto_range<<' '<<s.cast.auto_damage_bp<<'\n';
        fixed(out,s.cast.fixed_aim);
        out<<"CD "<<s.cooldowns.size()<<'\n';for(auto&c:s.cooldowns)out<<c.ability<<' '<<c.ready<<'\n';
        out<<"STATUS "<<s.effects.size()<<'\n';
        for(auto&e:s.effects){out<<int(e.kind)<<' ';ref(out,e.source);out<<e.end_tick<<' '<<e.next_tick<<' '<<e.bp<<' '<<e.amount<<' '<<e.ability<<'\n';}
    }
    out<<"QUEUE "<<queued_<<'\n';
    for(auto&[source,q]:queue_)for(auto&cmd:q){
        ref(out,cmd.source);ref(out,cmd.target);out<<cmd.serial<<' '<<int(cmd.kind)<<' '<<cmd.ability<<'\n';
    }
    out<<"END\n";return out.str();
}
bool Battle::restore(std::string_view blob,const std::vector<FighterView>&views,const Rules&rules){
    if(blob.empty()||blob.size()>max_bytes||views.size()>max_states)return false;
    std::map<Ref,const FighterView*> active;
    std::set<int*> resources;
    for(auto&v:views)if(!view_valid(v)||!active.emplace(v.ref,&v).second||
                         !resources.insert(v.hp).second||!resources.insert(v.resource).second)return false;
    auto find=[&](Ref r)->const FighterView*{auto it=active.find(r);return it==active.end()?nullptr:it->second;};
    auto known=[&](Ref r){return !r||find(r)||dormant_player(r);};
    Reader r(blob);Battle next;unsigned version=0;size_t count=0;
    if(!r.word("SINGLE_BATTLE")||!r.number(version)||(version!=1&&version!=2)||
       !r.word("TICK")||!r.time(next.last_tick_)||!r.word("NEXT")||
       !r.time(next.next_event_)||next.next_event_==0||
       !r.word("STATES")||!r.number(count)||count>max_states)return false;
    for(size_t i=0;i<count;i++){
        Ref key;Snapshot s;
        if(!r.word("STATE")||!r.ref(key)||!valid_ref(key)||!known(key)||next.states_.count(key)||
           !r.ref(s.selected)||!known(s.selected)||!r.ref(s.auto_target)||!known(s.auto_target)||
           !r.time(s.gcd_ready)||!r.time(s.auto_ready)||!r.time(s.in_combat_until)||
           !r.number(s.last_serial)||!r.flag(s.dead))return false;
        const auto*v=find(key);
        if(v&&s.dead!=(*v->hp==0))return false;
        auto&c=s.cast;
        if(!r.word("CAST")||!r.ref(c.target)||!known(c.target)||!r.number(c.ability)||
           !r.number(c.serial)||!r.time(c.finish_tick)||!r.number(c.base_damage)||c.base_damage<0||c.base_damage>1000000||
           !r.flag(c.automatic)||!r.flag(c.active)||!r.number(c.stats_revision)||
           !r.number(c.auto_range)||c.auto_range<0||c.auto_range>100000||
           !r.number(c.auto_damage_bp)||c.auto_damage_bp<0||c.auto_damage_bp>100000)return false;
        if(version==2&&!fixed(r,c.fixed_aim))return false;
        if(c.active){
            if(!v||s.dead||!c.target||c.finish_tick<=next.last_tick_||c.stats_revision!=v->stats_revision||
               (c.automatic?(c.ability!=0||c.serial!=0):(!known_ability(c.ability,rules)||!c.serial||c.serial>s.last_serial)))return false;
            if(!c.automatic){
                const auto* d=rules.ability(c.ability);
                if(c.fixed_aim){
                    const auto& a=c.fixed_aim;
                    const auto telegraph=spatial::expand(a,d->target,key,c.finish_tick);
                    if(c.target!=key||a.space!=v->space||a.start_tick>next.last_tick_||
                       !spatial::valid(telegraph)||c.finish_tick-a.start_tick!=d->cast_ticks||
                       a.shape!=d->spatial_shape||a.range_centi!=d->range_centi||a.radius_centi!=d->radius_centi||
                       a.slope_bp!=d->spatial_slope_bp||a.max_targets!=d->max_targets)return false;
                }else if(d->spatial_shape!=spatial::Shape::none)return false; // no invented old aim
            }else if(!c.fixed_aim.empty())return false;
        }else if(c.target||c.ability||c.serial||c.finish_tick||c.base_damage||c.automatic||c.stats_revision||c.auto_range||c.auto_damage_bp||!c.fixed_aim.empty())return false;
        if(!c.automatic&&(c.auto_range||c.auto_damage_bp))return false;
        if(!v&&(s.selected||s.auto_target||s.cast.active))return false;
        size_t n=0;std::set<SkillId> skills;
        if(!r.word("CD")||!r.number(n)||n>4096)return false;
        for(size_t j=0;j<n;j++){
            Cooldown cd;
            if(!r.number(cd.ability)||!skills.insert(cd.ability).second||!known_ability(cd.ability,rules)||
               !r.time(cd.ready)||cd.ready<next.last_tick_)return false;
            s.cooldowns.push_back(cd);
        }
        std::set<EffectKind> kinds;
        if(!r.word("STATUS")||!r.number(n)||n>16)return false;
        for(size_t j=0;j<n;j++){
            int kind=0;Status e;
            if(!r.number(kind)||kind<0||kind>int(EffectKind::guard_once)||!persistent(EffectKind(kind))||
               !kinds.insert(EffectKind(kind)).second||!r.ref(e.source)||!valid_ref(e.source)||
               !r.time(e.end_tick)||!r.time(e.next_tick)||!r.number(e.bp)||e.bp<0||e.bp>100000||
               !r.number(e.amount)||e.amount<0||e.amount>INT32_MAX/4||!r.number(e.ability)||
               (e.ability&&!known_ability(e.ability,rules)))return false;
            e.kind=EffectKind(kind);
            if(e.kind==EffectKind::guard_once&&(e.bp<=0||e.bp>10000))return false;
            if(e.kind==EffectKind::dot){
                if(e.end_tick<next.last_tick_||e.next_tick<=next.last_tick_)return false;
            }else if(e.end_tick<=next.last_tick_||e.next_tick!=0||
                    (e.kind!=EffectKind::shield&&e.amount!=0))return false;
            s.effects.push_back(e);
        }
        if(s.dead&&(s.cast.active||s.auto_target||!s.effects.empty()))return false;
        next.states_.emplace(key,std::move(s));
    }
    if(!r.word("QUEUE")||!r.number(count)||count>16384)return false;
    for(size_t i=0;i<count;i++){
        Request cmd;int kind=0;
        if(!r.ref(cmd.source)||!find(cmd.source)||!r.ref(cmd.target)||!known(cmd.target)||
           !r.number(cmd.serial)||!r.number(kind)||kind<0||kind>int(CommandKind::Cancel)||!r.number(cmd.ability))
            return false;
        cmd.kind=CommandKind(kind);
        if(next.submit(cmd)!=SubmitCode::queued)return false;
    }
    if(!r.word("END")||!r.done())return false;
    *this=std::move(next);return true;
}
}
