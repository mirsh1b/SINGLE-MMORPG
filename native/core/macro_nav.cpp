#include "macro_nav.hpp"
#include "terrain.hpp"
#include <memory>
namespace mmo {
bool MacroNav::lookup(uint64_t key,std::vector<uint32_t>&out)const{
    std::lock_guard<std::mutex> guard(lock);
    auto it=memo.find(key);if(it==memo.end())return false;
    out=it->second;return true;
}
void MacroNav::remember(uint64_t key,const std::vector<uint32_t>&path)const{
    constexpr size_t entries=8192,nodes=1000000;
    if(path.size()>nodes)return;
    std::lock_guard<std::mutex> guard(lock);
    if(memo.count(key))return;
    while(!fifo.empty()&&(memo.size()>=entries||memo_nodes+path.size()>nodes)){
        auto old=fifo.front();fifo.pop_front();auto it=memo.find(old);
        if(it!=memo.end()){memo_nodes-=it->second.size();memo.erase(it);}
    }
    memo.emplace(key,path);fifo.push_back(key);memo_nodes+=path.size();
}
void Terrain::build_macro_graph(){
    nav_.reset();
    auto graph=std::make_shared<MacroNav>();
    graph->exits.resize(W*H);graph->component.assign(W*H,-1);
    // Edges are reciprocal: the legacy passage() walks exactly the same
    // SCALE+1 fine cells in either direction. Never infer from biome colors.
    for(int y=0;y<H;y++)for(int x=0;x<W;x++){
        int i=y*W+x;
        if(x+1<W&&passage(x,y,x+1,y)){graph->exits[i]|=1;graph->exits[i+1]|=2;}
        if(y+1<H&&passage(x,y,x,y+1)){graph->exits[i]|=4;graph->exits[i+W]|=8;}
    }
    constexpr int delta[]={1,-1,W,-W};
    std::vector<int> queue;queue.reserve(W*H);
    int component=0;
    for(int i=0;i<W*H;i++){
        if(graph->component[i]>=0)continue;
        queue.clear();queue.push_back(i);graph->component[i]=component;
        for(size_t n=0;n<queue.size();n++){
            int at=queue[n];
            for(int d=0;d<4;d++)if(graph->exits[at]&(1<<d)){
                int next=at+delta[d];
                if(graph->component[next]<0){graph->component[next]=component;queue.push_back(next);}
            }
        }
        ++component;
    }
    nav_=std::move(graph);
}
}
