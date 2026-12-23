#include "terrain.hpp"
#include <algorithm>
#include <array>
namespace mmo {
std::vector<Vec> Terrain::room_path(Vec from,Vec to,const Interior& room)const{
    // Bounded fine-grid search only for interior travel. Includes the two
    // real threshold cells and one street approach row; all walls are actual
    // Terrain::walkable constraints shared with directional movement.
    int x0=room.x,y0=room.y,w=room.w,h=room.h+1;
    auto in=[&](Vec p){return p.x>=x0&&p.x<x0+w&&p.y>=y0&&p.y<y0+h;};
    if(!in(from)||!in(to)||!clear(from)||!clear(to))return {};
    auto id=[&](Vec p){return (int(p.y)-y0)*w+int(p.x)-x0;};
    int a=id(from),b=id(to);
    std::vector<int> pred(w*h,-1),q;
    q.reserve(w*h);q.push_back(a);pred[a]=a;
    constexpr int dx[]={1,-1,0,0},dy[]={0,0,1,-1};
    for(size_t n=0;n<q.size()&&pred[b]<0;n++){
        int v=q[n];
        for(int d=0;d<4;d++){
            int x=v%w+dx[d],y=v/w+dy[d],next=y*w+x;
            if(x<0||x>=w||y<0||y>=h||pred[next]>=0)continue;
            if(y==h-1&&x+x0!=room.door_x&&x+x0!=room.door_x-1)continue;
            if(!clear({x+x0+.5,y+y0+.5}))continue;
            pred[next]=v;q.push_back(next);
        }
    }
    if(pred[b]<0)return {};
    std::vector<Vec> result;
    for(int i=b;;i=pred[i]){
        result.push_back({i%w+x0+.5,i/w+y0+.5});if(i==a)break;
    }
    std::reverse(result.begin(),result.end());
    if(distance(result.back(),to)>.01)result.push_back(to);
    return result;
}
}
