#pragma once
#include "world.h"

namespace riven {
// Transient broad phase for a single stage of a simulation tick. Store deque
// indices so appending units is safe. Never persist the bins or raw pointers.
struct Neighborhood {
    static constexpr int span=24;
    int width=0,height=0;
    vector<int> head,next,result;
    float radius=0;
    void clear(){width=height=0;}
    template<class Units>
    void build(const Units& units,int w,int h){
        width=int(w/span)+1;height=int(h/span)+1;
        head.assign(width*height,-1);next.resize(units.size());radius=0;
        for(int i=int(units.size())-1;i>=0;--i){
            const auto& e=units[i];
            int bin=clamp(int(e.p.z/span),0,height-1)*width+clamp(int(e.p.x/span),0,width-1);
            next[i]=head[bin];head[bin]=i;
            radius=max(radius,e.type().size);
        }
    }
    // Query storage lasts until the next lookup. Callers check the exact
    // footprint. Preserve entity order for aim ties and float accumulation.
    template<class Units>
    const vector<int>& query(const Units& units,V p,float r,bool ordered=true){
        result.clear();
        int size=int(units.size());
        if(!width||int(next.size())>size){
            for(int i=0;i<size;++i)result.push_back(i);
            return result;
        }
        int left=clamp(int((p.x-r)/span),0,width-1),right=clamp(int((p.x+r)/span),0,width-1);
        int top=clamp(int((p.z-r)/span),0,height-1),bottom=clamp(int((p.z+r)/span),0,height-1);
        for(int y=top;y<=bottom;++y)for(int x=left;x<=right;++x)
            for(int i=head[y*width+x];i>=0;i=next[i])result.push_back(i);
        if(ordered&&(left!=right||top!=bottom))std::sort(result.begin(),result.end());
        for(int i=int(next.size());i<size;++i)result.push_back(i);
        return result;
    }
};
}
