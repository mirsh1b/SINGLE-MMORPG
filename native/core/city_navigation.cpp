#include "terrain.hpp"
#include <algorithm>
#include <cmath>
namespace mmo {
namespace {
std::vector<Vec> street_path(const Terrain&t,Vec from,Vec to){
    const int fx=int(from.x),fy=int(from.y),tx=int(to.x),ty=int(to.y);
    // Fine routing near occupied sector centres, bounded to a single city neighbourhood.
    if(std::abs(fx-tx)>150||std::abs(fy-ty)>150||!t.clear(from)||!t.clear(to))return {};
    int ox=std::max(0,std::min(fx,tx)-24),oy=std::max(0,std::min(fy,ty)-24);
    int w=std::min(FW,std::max(fx,tx)+25)-ox,h=std::min(FH,std::max(fy,ty)+25)-oy;
    auto id=[&](int x,int y){return (y-oy)*w+x-ox;};
    int a=id(fx,fy),b=id(tx,ty);std::vector<int> via(w*h,-1),queue{a};via[a]=a;
    const int dx[]={0,1,0,-1},dy[]={1,0,-1,0};
    for(size_t n=0;n<queue.size()&&via[b]<0;n++){int i=queue[n],x=i%w,y=i/w;
        for(int d=0;d<4;d++){int xx=x+dx[d],yy=y+dy[d];if(xx<0||yy<0||xx>=w||yy>=h)continue;
            int k=yy*w+xx;if(via[k]>=0||!t.walkable(ox+xx,oy+yy))continue;via[k]=i;queue.push_back(k);}
    }
    if(via[b]<0)return {};
    std::vector<Vec> reversed,result;
    for(int k=b;;k=via[k]){reversed.push_back({ox+k%w+.5,oy+k/w+.5});if(k==a)break;}
    for(auto it=reversed.rbegin();it!=reversed.rend();++it){Vec p=*it;
        if(result.size()>=2){auto u=result.back()-result[result.size()-2],v=p-result.back();
            if(std::abs(u.x*v.y-u.y*v.x)<1e-8&&u.x*v.x+u.y*v.y>0){result.back()=p;continue;}}
        result.push_back(p);}
    if(distance(result.back(),to)>.01)result.push_back(to);
    return result;
}
}
std::vector<Vec> Terrain::macro_path(Vec from,Vec to)const{
    if(!clear(from)||!clear(to))return {};
    if(auto simple=anchored_path(from,to);!simple.empty())return simple;
    if(auto street=street_path(*this,from,to);!street.empty())return street;
    // A city's solid outer wall may occupy the nominal sector centre.
    // Bridge each endpoint to an actually connected coarse gateway through a real street.
    struct Link{Vec point;std::vector<Vec> way;};
    auto links=[&](Vec p,bool forward){std::vector<Link> out;
        for(int radius=0;radius<=3&&out.size()<4;radius++)for(int j=-radius;j<=radius;j++)for(int i=-radius;i<=radius;i++){
            if(std::max(std::abs(i),std::abs(j))!=radius||out.size()>=4)continue;
            int x=int(p.x)/SCALE+i,y=int(p.y)/SCALE+j;
            Vec q=local(x,y);if(!clear(q)||(!passage(x,y,x+1,y)&&!passage(x,y,x-1,y)&&!passage(x,y,x,y+1)&&!passage(x,y,x,y-1)))continue;
            auto path=forward?street_path(*this,p,q):street_path(*this,q,p);if(!path.empty())out.push_back({q,std::move(path)});
        }return out;};
    auto starts=links(from,true),ends=links(to,false);
    for(auto& a:starts)for(auto& b:ends){auto middle=anchored_path(a.point,b.point);if(middle.empty())continue;
        auto out=a.way;out.insert(out.end(),middle.begin(),middle.end());out.insert(out.end(),b.way.begin(),b.way.end());return out;}
    return {};
}
}
