#include "route.h"
#include <functional>
#include <queue>

namespace riven {
void Navigation::buildRegions(bool landOnly){
    // next() only permits a diagonal when both orthogonal steps are open.
    // Four-way fills therefore give the same connected regions as its flows.
    vector<int> pending;
    pending.reserve(N);
    for(Domain d:{Land,Sea,Reef,Shallow}){
        if(landOnly&&d!=Land)continue;
        auto& labels=regions[d];
        labels.assign(N,0);
        for(int start=0;start<N;++start){
            if(labels[start]||!ok(start,d))continue;
            int label=start+1;
            pending.clear();
            labels[start]=label;
            pending.push_back(start);
            for(size_t n=0;n<pending.size();++n){
                int at=pending[n];
                for(int neighbor:{at-1,at+1,at-W,at+W}){
                    if(!ok(neighbor,d)||labels[neighbor])continue;
                    labels[neighbor]=label;
                    pending.push_back(neighbor);
                }
            }
        }
        routes[d]={};
        if(colossal)routes[d].build(*this,d);
    }
}

// Merge equal free runs within 24-cell blocks. Coastlines stay cell-exact,
// including one-cell straits. Gaps and diagonal corners never create gates.
void Navigation::RouteGraph::build(const Navigation& map,Domain d){
    constexpr int block=24;
    static_assert(4*block<255); // One byte per box, even with one gate per edge cell.
    int w=map.W;
    const auto& labels=map.regions[d];
    owner.assign(map.N,-1);
    for(int z=1;z<map.H-1;++z){
        int row=z*w;
        for(int x=1;x<w-1;){
            if(!labels[row+x]){++x;continue;}
            int left=x,limit=(x/block+1)*block;
            while(x<limit&&labels[row+x])++x;
            int above=owner[row-w+left];
            if(z%block&&above>=0&&boxes[above].left==left&&boxes[above].right==x-1)
                boxes[above].bottom=z;
            else{
                above=int(boxes.size());
                boxes.push_back({left,z,x-1,z});
            }
            std::fill(owner.begin()+row+left,owner.begin()+row+x,above);
        }
    }
    for(auto& box:boxes){
        // A gate records the outgoing span one cell inside the neighbor.
        box.begin=int(gates.size());
        auto side=[&](int first,int last,int stride,int offset){
            for(int i=first;i<=last;){
                int at=i,n=owner[i+offset];
                do{i+=stride;}while(i<=last&&owner[i+offset]==n);
                if(n<0)continue;
                const auto& other=boxes[n];
                int dx=box.left+box.right-other.left-other.right;
                int dz=box.top+box.bottom-other.top-other.bottom;
                int cost=1+int(sqrtf(float(dx*dx+dz*dz)));
                gates.push_back({n,at+offset,i-stride+offset,offset,cost});
            }
        };
        int tl=box.top*w+box.left,br=box.bottom*w+box.right;
        side(tl,box.top*w+box.right,1,-w);
        side(box.bottom*w+box.left,br,1,w);
        side(tl,box.bottom*w+box.left,w,-1);
        side(box.top*w+box.right,br,w,1);
        box.end=int(gates.size());
    }
    // Each adjacent pair shares just one contiguous edge. Expanding from
    // the destination records the local index of the gate back toward it.
    for(auto& gate:gates){
        const auto& neighbor=boxes[gate.neighbor];
        int i=neighbor.begin;
        while(i<neighbor.end&&gates[i].first!=gate.first-gate.offset)++i;
        assert(i<neighbor.end);
        gate.reverse=uint8_t(i-neighbor.begin);
    }
    paths.resize(boxes.size());
}

const vector<uint8_t>& Navigation::RouteGraph::route(int goal){
    auto& path=paths[goal];
    if(!path.empty())return path;
    // Cap each terrain graph at eight MiB of cached directions. Membership
    // never affects the route selected, so these are transient across saves.
    if((saved.size()+1)*boxes.size()>8*1024*1024&&!saved.empty()){
        vector<uint8_t>().swap(paths[saved.front()]);
        saved.pop_front();
    }
    saved.push_back(goal);
    path.assign(boxes.size(),255);
    using Visit=std::pair<int,int>;
    std::priority_queue<Visit,vector<Visit>,std::greater<Visit>> queue;
    vector<int> costs(boxes.size(),0x3fffffff);
    costs[goal]=0;
    queue.push({0,goal});
    while(!queue.empty()){
        auto [cost,current]=queue.top();queue.pop();
        if(cost!=costs[current])continue;
        const auto& box=boxes[current];
        for(int i=box.begin;i<box.end;++i){
            const auto& gate=gates[i];
            int n=gate.neighbor,next=cost+gate.cost;
            if(costs[n]<=next)continue;
            costs[n]=next;path[n]=gate.reverse;
            queue.push({next,n});
        }
    }
    return path;
}

V Navigation::RouteGraph::advance(const Navigation& map,V p,V target){
    int start=map.cell(p),src=owner[start],goal=owner[map.cell(target)];
    if(src==goal)return target;
    // Only take a shortcut if every cell is open. When looking ahead on a
    // route, enter only consecutive rectangles, so progress cannot oscillate.
    auto clear=[&](V end,const vector<uint8_t>* path){
        int x=int(p.x),z=int(p.z),at=start;
        int dx=end.x>p.x?1:-1,dz=end.z>p.z?1:-1;
        float ax=fabsf(end.x-p.x),az=fabsf(end.z-p.z);
        float u=dx>0?x+1-p.x:p.x-x,v=dz>0?z+1-p.z:p.z-z;
        int destX=int(end.x),destZ=int(end.z);
        while(x!=destX||z!=destZ){
            int prev=owner[at];
            if(x!=destX&&z!=destZ&&u*az==v*ax&&owner[at+dx]<0)return false;
            if(z==destZ||(x!=destX&&u*az<v*ax)){at+=dx;x+=dx;++u;}
            else{at+=map.W*dz;z+=dz;++v;}
            int current=owner[at];
            if(current<0)return false;
            if(path&&current!=prev&&((*path)[prev]==255||
                gates[boxes[prev].begin+(*path)[prev]].neighbor!=current))return false;
        }
        return true;
    };
    if(clear(target,nullptr))return target;
    const auto& path=route(goal);
    if(path[src]==255)return p;
    auto across=[&](const Gate& gate){
        V a=map.pos(gate.first),b=map.pos(gate.last);
        return V{clamp(p.x,a.x,b.x),clamp(p.z,a.z,b.z)};
    };
    // Keep groups spread across wide openings. First align on our side of
    // a narrow crossing if the adjacent cell is behind a corner.
    const auto& first=gates[boxes[src].begin+path[src]];
    V step=across(first);
    if(!clear(step,&path))return map.pos(map.cell(step)-first.offset);
    int at=first.neighbor;
    for(int i=0;i<4&&at!=goal;++i){
        const auto& gate=gates[boxes[at].begin+path[at]];
        V ahead=across(gate);
        if(!clear(ahead,&path))break;
        step=ahead;at=gate.neighbor;
    }
    return step;
}

V Navigation::snapLarge(V p,Domain d,int region,int required)const{
    const auto& labels=regions[d];
    int homeRegion=labels[cell(home(0))];
    if(d==Shallow)required=homeRegion;
    auto valid=[&](int i){
        return labels[i]&&(!required||labels[i]==required)&&
            (region<0||int(labels[i]!=homeRegion)==region);
    };
    if(valid(cell(p)))return p;
    // Find the nearest cell in each rectangle, avoiding a growing ring
    // search across hundreds of cells when clicking far out at sea.
    V best=p;float score=1e9f;
    for(auto& box:routes[d].boxes){
        V v={clamp(int(p.x),box.left,box.right)+.5f,clamp(int(p.z),box.top,box.bottom)+.5f};
        float d2=sq(v-p);
        if(d2<score&&valid(cell(v))){best=v;score=d2;}
    }
    return best;
}

Access Game::access(Kind k,V from,V target,float radius,V* destination)const{
    if(k<Raider||(!trainedUnit(k)&&k!=HQ)||radius<0)return Access::Blocked;
    Domain d=spec[k].domain;
    float limit=radius*radius;
    V best=nav.bounds(target,1.5f);
    if(sq(best-target)>limit)return Access::Blocked;
    if(d==Air||d==Hover){
        if(destination)*destination=best;
        return d==Air?Access::Support:Access::Direct;
    }
    const auto& labels=nav.regions[d];
    int origin=labels[nav.cell(from)];
    if(!origin)return Access::Blocked;
    auto route=[&](V point){
        int region=labels[nav.cell(point)];
        if(!region)return Access::Blocked;
        // The walking HQ's orders are kept outside the island ring by snap().
        if(d==Shallow&&!nav.colossal&&dist(point,nav.middle)<13*nav.scale)return Access::Blocked;
        if(d==Land&&!nav.sameLand(from,point))return k==Behemoth?Access::Blocked:Access::Ferry;
        return origin==region?Access::Direct:Access::Blocked;
    };
    Access bestRoute=route(best);
    if(radius>0&&bestRoute!=Access::Direct){
        // Search only the capture area. Prefer a direct route, then a point
        // well inside the circle so the unit can stop safely on the objective.
        int left=max(1,int(target.x-radius)),right=min(nav.W-2,int(target.x+radius));
        int top=max(1,int(target.z-radius)),bottom=min(nav.H-2,int(target.z+radius));
        for(int z=top;z<=bottom;++z)for(int x=left;x<=right;++x){
            int i=z*nav.W+x;
            if(!labels[i])continue;
            V p=nav.pos(i);
            if(sq(p-target)>limit){
                // Part of a coastal cell can lie in the ring even when its
                // center does not. Keep the point inside that legal cell.
                p=nav.bounds({clamp(target.x,p.x-.49f,p.x+.49f),
                              clamp(target.z,p.z-.49f,p.z+.49f)},1.5f);
                if(sq(p-target)>limit)continue;
            }
            Access option=route(p);
            if(option==Access::Blocked||(option==Access::Ferry&&bestRoute==Access::Direct))continue;
            if(option==bestRoute&&sq(p-target)>=sq(best-target))continue;
            best=p;bestRoute=option;
        }
    }
    if(destination&&bestRoute!=Access::Blocked)*destination=best;
    return bestRoute;
}

vector<V> RouteChart::trace(const Navigation& nav,Domain domain,V from,V goal){
    if(domain==Air||domain==Hover)return {from,goal};
    const auto& labels=nav.regions[domain];
    if(!labels[nav.cell(from)]||labels[nav.cell(from)]!=labels[nav.cell(goal)])return {};
    if(map!=nav.id||seed!=nav.seed||colossal!=nav.colossal||crossings!=nav.crossings){
        routes={};map=nav.id;seed=nav.seed;colossal=nav.colossal;crossings=nav.crossings;
    }
    auto& graph=routes[domain];
    if(graph.owner.empty())graph.build(nav,domain);
    vector<V> path{from};
    // advance() always passes a gate or first aligns at a corner. Limit
    // tracing so a bad preview can never stop the game.
    while(sq(path.back()-goal)>.0001f&&path.size()<2*graph.boxes.size()+2){
        V next=graph.advance(nav,path.back(),goal);
        if(sq(next-path.back())<.000001f)return {};
        path.push_back(next);
    }
    return sq(path.back()-goal)<=.0001f?path:vector<V>{};
}

V fitSlot(const Game& game,const Entity& unit,V center,V slot,V direction,int rank,float radius){
    auto domain=unit.type().domain;
    if(domain==Air||domain==Hover)return slot;
    V goal=center;
    Access route=game.access(unit.k,unit.p,center,radius,&goal);
    if(route==Access::Blocked)return slot;
    auto legal=[&](V point){
        return (!radius||sq(point-center)<(radius-.2f)*(radius-.2f))&&
            game.access(unit.k,goal,point)==Access::Direct;
    };
    if(legal(slot))return slot;
    // An offset across a bay must not turn a direct trip into a lift (or
    // vice versa). Fold the outer ranks into a file along the bank.
    float interval=2*unit.type().size+.35f;
    float back=min(radius?radius-.4f:18.f,interval*(1+rank/2));
    for(;back>.2f;back-=.5f){
        V shift=direction*((rank%2?1.f:-1.f)*back);
        if(legal(goal+shift))return goal+shift;
        if(legal(goal-shift))return goal-shift;
    }
    return goal;
}
}
