#include "loot.hpp"
#include <charconv>
#include <locale>
#include <sstream>
#include <type_traits>
namespace mmo::items {
namespace {
class Reader{
    std::istringstream in;
public:
    explicit Reader(std::string_view s):in(std::string(s)){in.imbue(std::locale::classic());}
    bool word(std::string_view e){std::string s;return bool(in>>s)&&s==e;}
    template<class T>bool number(T&out){
        static_assert(std::is_integral<T>::value);
        std::string s;if(!(in>>s)||s.empty()||s.size()>24)return false;
        T v{};const auto r=std::from_chars(s.data(),s.data()+s.size(),v);
        if(r.ec!=std::errc{}||r.ptr!=s.data()+s.size())return false;
        out=v;return true;
    }
    bool done(){in>>std::ws;return in.eof();}
};
void write_death(std::ostream&s,const DeathInput&d){
    s<<int(d.victim_kind)<<' '<<d.key.victim<<' '<<d.key.life<<' '<<d.event_id<<' '<<d.tick<<' '<<d.killer<<' '
      <<d.level<<' '<<int(d.source)<<' '<<int(d.material)<<' '<<d.x_centi<<' '<<d.y_centi<<' '<<d.space<<' '<<int(d.roll_table);
}
bool read_death(Reader&r,DeathInput&d,int version){
    int kind=0,source=0,mat=0,table=1;
    if(!r.number(kind)||kind!=3||!r.number(d.key.victim)||!d.key.victim||!r.number(d.key.life)||!d.key.life||
       !r.number(d.event_id)||!d.event_id||!r.number(d.tick)||d.tick>UINT64_MAX-3000||
       !r.number(d.killer)||!valid_owner(d.killer)||!r.number(d.level)||!grade_for_level(d.level)||
       !r.number(source)||source<0||source>3||!r.number(mat)||mat<int(Family::ore)||mat>int(Family::herb)||
       !r.number(d.x_centi)||d.x_centi<0||d.x_centi>=1000000||!r.number(d.y_centi)||d.y_centi<0||d.y_centi>=1000000||
       !r.number(d.space)||d.space)return false;
    if(version>=2&&(!r.number(table)||table<1||table>2))return false;
    d.victim_kind=uint8_t(kind);d.source=LootSource(source);d.material=Family(mat);d.roll_table=uint8_t(table);return true;
}
bool death_same(const DeathInput&a,const DeathInput&b){
    return a.key==b.key&&a.victim_kind==b.victim_kind&&a.event_id==b.event_id&&a.tick==b.tick&&
           a.killer==b.killer&&a.level==b.level&&a.source==b.source&&a.material==b.material&&
           a.x_centi==b.x_centi&&a.y_centi==b.y_centi&&a.space==b.space&&a.roll_table==b.roll_table;
}
bool spec_same(const DropSpec&a,const DropSpec&b){
    if(a.definition!=b.definition||a.quality!=b.quality||a.qty!=b.qty)return false;
    for(size_t i=0;i<2;++i)if(a.affixes[i].kind!=b.affixes[i].kind||a.affixes[i].amount!=b.affixes[i].amount)return false;
    return true;
}
}
std::string encode_loot(const LootAuthority&l){
    std::ostringstream s;s.imbue(std::locale::classic());
    s<<"SINGLE_LOOT 2\nSEED "<<l.seed_<<"\nVICTIMS "<<l.last_death_.size()<<'\n';
    for(const auto&[id,d]:l.last_death_){write_death(s,d);s<<'\n';}
    s<<"DROPS "<<l.drops_.size()<<'\n';
    for(const auto&[key,v]:l.drops_){
        write_death(s,v.death);
        s<<' '<<v.spec.definition<<' '<<int(v.spec.quality)<<' '<<v.spec.qty;
        for(auto a:v.spec.affixes)s<<' '<<int(a.kind)<<' '<<a.amount;
        s<<' '<<v.expires<<' '<<v.claimed<<'\n';
    }
    return s.str()+"END\n";
}
bool decode_loot(std::string_view data,LootAuthority&live){
    if(data.empty()){live=LootAuthority(live.seed());return true;}
    if(data.size()>32*1024*1024)return false;
    Reader r(data);int version=0;uint64_t seed=0;size_t n=0;
    if(!r.word("SINGLE_LOOT")||!r.number(version)||(version!=1&&version!=2)||
       !r.word("SEED")||!r.number(seed)||seed!=live.seed()||
       !r.word("VICTIMS")||!r.number(n)||n>100000)return false;
    LootAuthority next(seed);
    for(size_t i=0;i<n;++i){
        DeathInput d;
        if(!read_death(r,d,version)||!next.last_death_.emplace(d.key.victim,d).second)return false;
    }
    if(!r.word("DROPS")||!r.number(n)||n>100000)return false;
    for(size_t i=0;i<n;++i){
        Drop d;int q=0;
        if(!read_death(r,d.death,version)||!r.number(d.spec.definition)||!r.number(q)||q<0||q>3||!r.number(d.spec.qty))return false;
        d.spec.quality=Quality(q);
        for(auto&a:d.spec.affixes){int k=0;
            if(!r.number(k)||k<0||k>int(AffixKind::speed_bp)||!r.number(a.amount))return false;
            a.kind=AffixKind(k);
        }
        if(!r.number(d.expires)||d.expires!=d.death.tick+3000||!r.number(d.claimed)||d.claimed>uint64_t(INT64_MAX)-1)return false;
        auto it=next.last_death_.find(d.death.key.victim);
        if(it==next.last_death_.end()||d.death.key.life>it->second.key.life||d.death.tick>it->second.tick||
           (d.death.key.life==it->second.key.life&&!death_same(d.death,it->second))||
           !d.spec||!spec_same(d.spec,next.roll(d.death))||
           !next.drops_.emplace(d.death.key,d).second)return false;
    }
    if(!r.word("END")||!r.done())return false;
    live=std::move(next);return true;
}
}
