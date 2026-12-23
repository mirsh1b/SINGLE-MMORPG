#include "geometry.hpp"
#include <algorithm>
#include <array>
#include <cmath>

namespace mmo::arena {
namespace {
Vec relative(Vec p){return {p.x-origin_x,p.y-origin_y};}
Vec world(Vec p){return {p.x+origin_x,p.y+origin_y};}
double len(Vec a){return std::hypot(a.x,a.y);}
bool finite(Vec p){return std::isfinite(p.x)&&std::isfinite(p.y);}
bool in_bounds(Vec p){return finite(p)&&p.x>=0&&p.x<width&&p.y>=0&&p.y<height;}
Vec center(int i){return world({i%width+.5,i/width+.5});}
}
bool cell_clear(int x,int y){
    if(x<=0||x>=width-1||y<=0||y>=height-1)return false;
    // Rotationally symmetric cover, same actual obstruction for both players.
    if((x>=8&&x<10&&y>=5&&y<7)||(x>=14&&x<16&&y>=11&&y<13))return false;
    return true;
}
Vec spawn(bool right){return world(right?Vec{18.5,8.5}:Vec{5.5,9.5});}
bool clear(Vec p,double radius){
    auto r=relative(p);if(!in_bounds(r)||!std::isfinite(radius)||radius<0||radius>.45)return false;
    for(double dy:{-radius,radius})for(double dx:{-radius,radius})
        if(!cell_clear(int(std::floor(r.x+dx)),int(std::floor(r.y+dy))))return false;
    return cell_clear(int(std::floor(r.x)),int(std::floor(r.y)));
}
Vec move(Vec p,Vec d){
    if(!clear(p)||!finite(d)||len(d)>100)return p;
    // Keep fast movement/techniques from tunneling through actual pillars/walls.
    int n=std::max(1,int(std::ceil(len(d)/.18)));Vec step=d*(1.0/n);
    for(int i=0;i<n;++i){
        Vec x=p+Vec{step.x,0};if(clear(x))p=x;
        Vec y=p+Vec{0,step.y};if(clear(y))p=y;
    }
    return p;
}
bool los(Vec a,Vec b){
    if(!clear(a)||!clear(b))return false;
    Vec d=b-a;int n=std::max(1,int(std::ceil(len(d)/.10)));
    for(int i=0;i<=n;++i){Vec p=a+d*(double(i)/n);if(!clear(p,.03))return false;}
    return true;
}
std::vector<Vec> path(Vec a,Vec b){
    if(!clear(a)||!clear(b))return {};
    auto u=relative(a),v=relative(b);
    const int first=int(u.y)*width+int(u.x),last=int(v.y)*width+int(v.x);
    if(first==last)return {b};
    std::array<int,width*height> pred,q;pred.fill(-1);
    int read=0,write=0;q[write++]=first;pred[first]=first;
    while(read<write&&pred[last]<0){
        int i=q[read++],x=i%width,y=i/width;
        constexpr int dx[]={1,-1,0,0},dy[]={0,0,1,-1};
        for(int k=0;k<4;++k){
            const int nx=x+dx[k],ny=y+dy[k];
            if(!cell_clear(nx,ny))continue;
            int next=ny*width+nx;if(pred[next]>=0)continue;
            pred[next]=i;q[write++]=next;
        }
    }
    if(pred[last]<0)return {};
    std::vector<Vec> out;
    for(int i=last;i!=first;i=pred[i])out.push_back(center(i));
    out.push_back(center(first));std::reverse(out.begin(),out.end());
    if(len(out.back()-b)>.01)out.push_back(b);
    return out;
}
}
