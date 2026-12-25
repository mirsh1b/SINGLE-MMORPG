#include "ai_pack.hpp"
#include "ai_internal.hpp"

namespace mmo::combat::ai::detail {
namespace {
bool engaged(const Unit&u){
    return u.phase==Phase::alert||u.phase==Phase::chase||u.phase==Phase::fight;
}
bool same_pack(const Unit&a,const Unit&b){
    return b.fighter.ref.kind==Kind::creature&&alive(b)&&a.den>=0&&a.den==b.den&&
           a.species==b.species&&a.fighter.space==b.fighter.space&&a.fighter.ref!=b.fighter.ref;
}
bool within_den(const Unit&u,const MobProfile&m,Point p){
    return distance(p,u.den_center)<=std::min(m.leash_cap,u.roam+m.leash_bonus);
}
bool in_camp(const Unit&u,const Context&c,const MobProfile&m){
    auto p=position(u.fighter);
    return within_den(u,m,p)&&!c.ground.protected_zone(u.fighter.space,p);
}
bool recruitable(const Unit&u,const Unit&leader,const Unit&victim,const Context&c,const MobProfile&m){
    if(u.phase!=Phase::patrol||u.desired_target||u.assist_leader||!same_pack(leader,u)||
       distance(position(u.fighter),position(leader.fighter))>m.assist)return false;
    return in_camp(u,c,m)&&mob_target_eligible(u,victim,c,m)&&visible(u,leader,c);
}
}
bool mob_target_eligible(const Unit&u,const Unit&t,const Context&c,const MobProfile&m){
    return t.fighter.ref.kind!=Kind::creature&&hostile(u,t,c)&&
           !c.ground.protected_zone(t.fighter.space,position(t.fighter))&&within_den(u,m,position(t.fighter));
}
const Unit* assist_victim(const Unit&u,Ref leader_ref,const Context&c,const MobProfile&m){
    if(!m.assist||!leader_ref)return nullptr;
    auto* leader=c.senses.find(leader_ref);
    if(!leader||!same_pack(u,*leader)||!engaged(*leader)||leader->assist_leader||
       !leader->desired_target||!in_camp(*leader,c,m))return nullptr;
    auto* victim=c.senses.find(leader->desired_target);
    return victim&&mob_target_eligible(*leader,*victim,c,m)&&mob_target_eligible(u,*victim,c,m)?victim:nullptr;
}
const Unit* recruit_assistant(Brain&b,const Unit&u,const Context&c,const MobProfile&m){
    if(!m.assist||u.den<0)return nullptr;
    const auto& peers=c.senses.den_members(u.fighter.space,u.den);
    const Unit *best=nullptr,*target=nullptr;
    double best_distance=0;
    for(auto* leader:peers){
        auto gap=distance(position(u.fighter),position(leader->fighter));
        if(gap>m.assist)continue;
        auto* victim=assist_victim(u,leader->fighter.ref,c,m);
        if(!victim||!recruitable(u,*leader,*victim,c,m))continue;
        // The entire den, not just the leader's immediate neighbours, can
        // hold a live reservation. An assistant pursuing a moving target
        // cannot be silently replaced simply by leaving the call radius.
        Ref elected=u.fighter.ref;bool occupied=false;
        for(auto* peer:peers){
            if(!same_pack(*leader,*peer))continue;
            if(peer->assist_leader==leader->fighter.ref&&engaged(*peer)&&peer->desired_target&&in_camp(*peer,c,m)){
                occupied=true;break;
            }
            if(peer->fighter.ref<elected&&recruitable(*peer,*leader,*victim,c,m))
                elected=peer->fighter.ref;
        }
        if(occupied||elected!=u.fighter.ref)continue;
        if(!best||gap<best_distance||(gap==best_distance&&leader->fighter.ref<best->fighter.ref)){
            best=leader;target=victim;best_distance=gap;
        }
    }
    if(best)b.assist_leader=best->fighter.ref;
    return target;
}
const Unit* formation_anchor(const Unit&u,const Unit&t,const Context&c,const MobProfile&m){
    if(!m.assist||u.den<0||!engaged(u)||u.desired_target!=t.fighter.ref)return nullptr;
    const auto& peers=c.senses.den_members(u.fighter.space,u.den);
    auto participating=[&](const Unit&v){
        return (v.fighter.ref==u.fighter.ref||same_pack(u,v))&&alive(v)&&engaged(v)&&
               v.desired_target==t.fighter.ref&&
               distance(position(v.fighter),position(t.fighter))<=m.assist+m.reach&&in_camp(v,c,m);
    };
    const Unit* anchor=nullptr;
    for(auto* peer:peers)
        if(participating(*peer)&&!peer->assist_leader&&(!anchor||peer->fighter.ref<anchor->fighter.ref))
            anchor=peer;
    if(!anchor||anchor->fighter.ref==u.fighter.ref)return nullptr;
    const Unit* wing=nullptr;
    auto priority=[&](const Unit&v){return std::make_tuple(v.assist_leader!=anchor->fighter.ref,v.fighter.ref);};
    for(auto* peer:peers)
        if(participating(*peer)&&peer->fighter.ref!=anchor->fighter.ref&&(!wing||priority(*peer)<priority(*wing)))
            wing=peer;
    if(!wing||wing->fighter.ref!=u.fighter.ref||!visible(u,*anchor,c))return nullptr;
    // Coincident leader/target has no meaningful orientation.
    return distance(position(anchor->fighter),position(t.fighter))>=20?anchor:nullptr;
}
bool flank_point(const Unit&t,const Unit&anchor,const MobProfile&m,Point p){
    auto center=position(t.fighter),lead=position(anchor.fighter);
    double r=distance(center,p),a=distance(center,lead);
    if(a<20||r<m.reach*(m.ranged?.48:.50)||r>m.reach)return false;
    double dot=(double(lead.x)-center.x)*(double(p.x)-center.x)+(double(lead.y)-center.y)*(double(p.y)-center.y);
    // >= 60 degrees apart from the real leader, using a position in attack
    // range. No backstab or directional damage bonus is invented.
    return dot<=a*r*.5;
}
bool flank_position(const Unit&u,const Unit&t,const Unit&anchor,const Context&c,const MobProfile&m,Point&answer){
    auto source=position(u.fighter),center=position(t.fighter),lead=position(anchor.fighter);
    double angle=std::atan2(double(lead.y)-center.y,double(lead.x)-center.x);
    constexpr double quarter_turn=1.5707963267948966;
    struct Candidate{Point p;double cost;};
    std::vector<Candidate> options;
    for(int ring=0;ring<2;ring++)for(double side:{-1.,1.})for(double sweep:{1.,1.5}){
        int radius=m.reach*(ring?65:82)/100;
        double direction=angle+side*quarter_turn*sweep;
        Point q{int32_t(std::lround(center.x+std::cos(direction)*radius)),
                int32_t(std::lround(center.y+std::sin(direction)*radius))};
        if(!flank_point(t,anchor,m,q)||!within_den(u,m,q)||!c.ground.clear(u.fighter.space,q)||
           c.ground.protected_zone(u.fighter.space,q))continue;
        auto projected=u.fighter;projected.x_centi=q.x;projected.y_centi=q.y;
        if(!c.rules.los(projected,t.fighter))continue;
        options.push_back({q,distance(source,q)+ring*25.});
    }
    std::sort(options.begin(),options.end(),[](auto&a,auto&b){
        return std::tie(a.cost,a.p.x,a.p.y)<std::tie(b.cost,b.p.x,b.p.y);
    });
    for(size_t i=0;i<std::min<size_t>(4,options.size());++i)
        if(c.ground.reachable(u.fighter.space,source,options[i].p)){answer=options[i].p;return true;}
    return false;
}
}
