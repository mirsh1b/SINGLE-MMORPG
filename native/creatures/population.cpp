#include "authoring.hpp"
#include <algorithm>
#include <cmath>
namespace mmo::creatures {
namespace {
GrowthZone at(const Terrain&t,int x,int y){return growth_zone(t.region(x/SCALE,y/SCALE),x/SCALE,y/SCALE);}
bool wild(const Terrain&t,int x,int y,GrowthZone zone){
    const auto tile=t.fine(x,y);
    return int(tile)<=int(Tile::ash)&&at(t,x,y)==zone&&t.clear({x+.5,y+.5});
}
}
bool CampWriter::species(int slot,const char* key,const char* name){
    if(slot<0||slot>=4||!key||!*key||!name||!*name)return false;
    auto& s=p_.species_[slot+(east_?4:0)];if(!s.key.empty())return false;
    for(const auto& item:p_.species_)if(item.key==key)return false;
    s={key,name};return true;
}
bool CampWriter::camp(int x,int y,int slot,int low,int high,int count,int leash,int respawn){
    if(slot<0||slot>=4||count<1||count>12||leash<1||leash>12||respawn<0||
       x<2||y<2||x>=FW-2||y>=FH-2||low<1||low>high)return false;
    auto b=land_.region(x/SCALE,y/SCALE);
    if(((b==Region::green&&y/SCALE<143)||b==Region::frost)==east_)return false;
    auto zone=at(land_,x,y);const auto band=rule(zone);const int kind=slot+(east_?4:0);
    if(low<band.low||high>band.high||p_.species_[kind].key.empty())return false;
    for(const auto& d:p_.dens_)if(d.x==x&&d.y==y)return false;
    for(const auto& s:land_.landmarks()){
        auto centre=local(s.x,s.y);int rx=s.kind==SiteKind::town?40:5,ry=s.kind==SiteKind::town?34:5;
        if(std::abs(x-centre.x)<=rx+leash&&std::abs(y-centre.y)<=ry+leash)return false;
    }
    std::vector<Vec> candidates,chosen;
    for(int dy=-leash;dy<=leash;++dy)for(int dx=-leash;dx<=leash;++dx)
        if(dx*dx+dy*dy<=leash*leash&&wild(land_,x+dx,y+dy,zone))candidates.push_back({x+dx+.5,y+dy+.5});
    auto noise=[&](Vec v){return mix(uint32_t(v.y)*FW+uint32_t(v.x)+p_.seed_);};
    std::sort(candidates.begin(),candidates.end(),[&](Vec a,Vec b){auto ka=noise(a),kb=noise(b);return ka==kb?(a.y==b.y?a.x<b.x:a.y<b.y):ka<kb;});
    for(Vec c:candidates){bool spaced=true;for(Vec other:chosen)if(distance(c,other)<2.2)spaced=false;
        if(spaced)chosen.push_back(c);
        if(int(chosen.size())==count)break;
    }
    if(int(chosen.size())!=count)return false;
    int ordinal=int(p_.dens_.size());
    p_.dens_.push_back({x,y,kind,low,high,count,leash,respawn,zone});
    for(int i=0;i<count;++i){Creature c;c.id=uint32_t((y*FW+x)*16+i+1);c.kind=kind;c.den=ordinal;
        auto h=mix(c.id^p_.seed_);c.level=low+int(h%uint32_t(high-low+1));
        c.pos=c.home=c.goal=chosen[i];c.next=1+h%32;p_.members_.push_back(c);
    }return true;
}
Population::Population(const Terrain&t,uint32_t seed):seed_(seed){
    CampWriter west(*this,t,false),east(*this,t,true);spawn_west(west);spawn_east(east);if(t.starter_layout())spawn_starter(west,t,dens_);
}
void Population::step(const Terrain&t,uint64_t time,const std::set<uint32_t>* blocked,const std::map<uint32_t,int>* speed_bp){
    constexpr int dx[]={1,0,-1,0},dy[]={0,1,0,-1};
    // Camp members occupy stable contiguous ranges; only their actual
    // neighbours can contest this small home patrol. Never scan all mobs.
    std::vector<std::pair<size_t,size_t>> ranges(dens_.size(),{members_.size(),members_.size()});
    for(size_t i=0;i<members_.size();++i){auto& r=ranges[members_[i].den];
        if(r.first==members_.size())r.first=i;
        r.second=i+1;}
    for(auto& c:members_){
        if((blocked&&blocked->count(c.id))||time<c.next)continue;
        if(!c.walking){
            auto& d=dens_[c.den];const auto rot=mix(c.id^seed_^uint32_t(time));bool found=false;
            for(int j=0;j<4;++j){int k=(j+rot)%4,x=int(c.pos.x)+dx[k],y=int(c.pos.y)+dy[k];
                auto dest=Vec{x+.5,y+.5};
                if(!wild(t,x,y,d.zone)||distance(dest,{d.x+.5,d.y+.5})>d.leash)continue;
                bool taken=false;auto range=ranges[c.den];
                for(size_t i=range.first;i<range.second;++i){const auto&o=members_[i];
                    if(o.id!=c.id&&o.den==c.den&&(distance(dest,o.goal)<.6||distance(dest,o.pos)<.6)){taken=true;break;}}
                if(taken)continue;
                c.goal=dest;if(dx[k])c.facing=dx[k];c.walking=found=true;break;
            }
            if(!found){c.next=time+11;continue;}
        }
        auto dir=c.goal-c.pos;double len=distance(dir,{});
        auto it=speed_bp?speed_bp->find(c.id):std::map<uint32_t,int>::const_iterator{};
        double step=.12*(speed_bp&&it!=speed_bp->end()?it->second/10000.:1.);
        if(step<=0)continue;
        c.pos=t.move(c.pos,dir*(step/std::max(step,len)));
        if(distance(c.pos,c.goal)<.005){c.pos=c.goal;c.walking=false;++c.moves;c.next=time+10+mix(c.id+uint32_t(time))%32;}
    }
}
}
