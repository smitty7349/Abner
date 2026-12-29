// Included by orders.cpp. No per-frame randomness or wall clocks.
#pragma once
namespace riven {
namespace {
void fieldNotice(Game& g,const string& text){
    g.recovery.message=text;
    g.recovery.eventTick=g.ticks;
}
bool fieldEnabled(const Game& g){return !g.practice&&g.combatRewards;}
}

// Rebuild the affected domain only when a crossing actually opens or closes.
// Flow keys restored earlier in the checkpoint must use the restored decks.
void FieldState::routes(Game& g,bool restoring)const{
    auto& nav=g.nav;
    auto previous=std::move(nav.deck);
    nav.deck.clear();
    nav.crossings=0;
    for(auto& s:spans)if(s.hp){
        if(nav.deck.empty())nav.deck.assign(nav.N,0);
        int start=nav.cell(s.a),end=nav.cell(s.b);
        int step=s.a.x==s.b.x?nav.W:1,side=step==1?nav.W:1;
        for(int i=start;i<=end;i+=step)
            for(int j:{i-side,i,i+side})nav.deck[j]=1;
        nav.crossings=(nav.crossings*16777619u+start)*16777619u+end;
    }
    if(nav.deck.empty()&&previous.empty())return;
    auto cached=std::move(nav.cache);
    nav.cache.clear();
    nav.buildRegions(true);
    if(restoring){
        for(auto& flow:cached)nav.cacheFlow(flow.goal,flow.domain);
        return;
    }
    if(previous.empty())return;
    auto displaced=[&](V& p){
        int i=nav.cell(p);
        if(previous[i]&&!nav.ok(i,Land))p=nav.snap(p,Land);
    };
    for(auto& e:g.all){
        if(e.type().domain==Land&&e.mobile()){
            if(!e.carrier)displaced(e.p);
            for(auto& o:e.orders)displaced(o.p);
        }
        if(transport(e.k)&&e.hasDrop)displaced(e.drop);
    }
    for(auto& flag:g.flags)if(flag.dropped)displaced(flag.p);
}

int FieldState::nearbySpan(V p,float radius,bool standing)const{
    int best=-1;
    for(int i=0;i<int(spans.size());++i){
        if(standing&&!spans[i].hp)continue;
        float d=spans[i].gap(p);
        if(d<=radius){best=i;radius=d;}
    }
    return best;
}
Span FieldState::survey(const Navigation& nav,V p)const{
    Span best{};
    float score=1.e6f;
    // Search across the channel in both directions. Score nearby runs ahead
    // of shorter spans elsewhere so the preview follows the engineer.
    for(int x=max(2,int(p.x)-7);x<=min(nav.W-3,int(p.x)+7);++x)
        for(int z=max(2,int(p.z)-7);z<=min(nav.H-3,int(p.z)+7);++z){
            int start=z*nav.W+x;
            if(nav.depth[start]>=0||sq(nav.pos(start)-p)>49)continue;
            for(int step:{1,nav.W}){
                int a=start,b=start;
                auto inside=[&](int i){return i%nav.W>1&&i%nav.W<nav.W-2&&i/nav.W>1&&i/nav.W<nav.H-2;};
                while(inside(a)&&nav.depth[a]<=.58f&&b-a<spanLength*step)a-=step;
                while(inside(b)&&nav.depth[b]<=.58f&&b-a<spanLength*step)b+=step;
                if(!inside(a)||!inside(b)||nav.depth[a]<=.58f||nav.depth[b]<=.58f||b-a<4*step)continue;
                Span candidate{nav.pos(a),nav.pos(b)};
                float weight=sq(nav.pos(start)-p)+.02f*(b-a)/step;
                if(weight>=score)continue;
                bool busy=false;
                for(int i=a;i<=b;i+=step)if(nearbySpan(nav.pos(i),3)>=0){busy=true;break;}
                if(!busy){score=weight;best=candidate;}
            }
        }
    return best;
}
string FieldState::order(Game& g,Entity* e,int action){
    if(g.winner>=0||!fieldEnabled(g))return "Field logistics is available in live battles.";
    if(!e||e->side||!e->up()||e->disabledUntil>g.ticks)return "Select a ready engineer or artillery unit.";
    if(action==7203){
        if(e->k!=Arty||e->experimental)return "Select standard siege artillery to shell a crossing.";
        int target=nearbySpan(e->p,e->type().range,true);
        if(target<0)return "Move within 27 units of a standing bridge.";
        if(e->cd>0)return "Wait for artillery to reload.";
        auto& span=spans[target];
        V p{clamp(e->p.x,span.a.x,span.b.x),clamp(e->p.z,span.a.z,span.b.z)};
        e->cd=g.reloadDelay(*e);
        e->face=atan2f(p.x-e->p.x,e->p.z-p.z);
        g.fx.push_back({e->p,p,1.4f,.4f,.24f,.24f,0,false});
        blast(g,p,0);
        return span.hp?"Bridge hit. "+std::to_string(span.hp)+" HP left.":"Crossing destroyed.";
    }
    if(e->k!=Engineer||!g.idle(*e)||e->partner)return "Stop an unpaired hover engineer at a narrow channel.";
    int index=nearbySpan(e->p,7);
    Span span=index>=0?spans[index]:survey(g.nav,e->p);
    if(sq(span.b-span.a)<1)return "Find water up to 48 units wide. Move the engineer onto the channel.";
    if(index<0&&spans.size()>=spanLimit)return "All 24 bridge sites used. Rebuild an existing site.";
    if(span.hp&&(!span.until||action==7201))return "Bridge already open here.";
    bool pontoon=action==7201;
    int cost=pontoon?100:span.hp?140:240;
    if(g.team[0].metal<cost)return "Crossing needs "+std::to_string(cost)+" metal.";
    for(auto& b:g.all)if(!b.mobile()&&b.active()&&span.gap(b.p)<b.type().size+1.5f)
        return "Span obstructed. Try a different crossing.";
    g.team[0].metal-=cost;
    bool opened=!span.hp;
    span.hp=pontoon?100:260;
    span.until=pontoon?g.ticks+pontoonTicks:0;
    if(index<0)spans.push_back(span);
    else spans[index]=span;
    if(opened)routes(g);
    return pontoon?"Pontoon deployed for 90 seconds.":"Steel bridge open to all sides.";
}

int FieldState::wind(const Game& g)const{return (g.nav.seed+g.ticks/(60*ticksPerSecond))%8;}
V FieldState::drift(const Game& g)const{return unit(wind(g)*pi*.25f);}
void FieldState::ignite(Game& g,int cell,int source){
    auto& tile=g.cover[cell];
    if(!tile.trees||tile.spent||flames.size()>=flameLimit||g.career.sky(g.ticks,g.nav.seed)==2)return;
    flames.push_back({cell,g.ticks+burnTicks,source});
    tile.spent=true;
    if(!source)tile.cleared=true;
    else if(!tile.cleared)g.unseenClearings.push_back(cell);
}
void FieldState::mark(Game& g,const Scar& scar,int amount)const{
    int r=int(ceilf(scar.radius));
    for(int z=max(0,int(scar.p.z)-r);z<=min(g.nav.H-1,int(scar.p.z)+r);++z)
        for(int x=max(0,int(scar.p.x)-r);x<=min(g.nav.W-1,int(scar.p.x)+r);++x){
            int i=z*g.nav.W+x;
            if(sq(g.nav.pos(i)-scar.p)<=scar.radius*scar.radius)
                g.cover[i].craters=static_cast<unsigned short>(g.cover[i].craters+amount);
        }
}
void FieldState::blast(Game& g,V p,int source,bool nuclear){
    if(!fieldEnabled(g))return;
    float radius=nuclear?nukeRadius:2.5f;
    for(auto& span:spans)if(span.hp&&span.gap(p)<=radius+1.5f){
        span.hp=max(0,span.hp-(nuclear?260:70));
        if(!span.hp){
            span.until=0;
            g.fx.push_back({span.center(),span.center(),0,3,1.2f,1.2f,source,true});
            routes(g);
            fieldNotice(g,"Bridge destroyed. Land routes updated.");
        }
    }
    if(!nuclear&&g.nav.depth[g.nav.cell(p)]<0)return;
    if(std::none_of(scars.begin(),scars.end(),[&](auto& s){return s.radius>=radius&&sq(p-s.p)<1;})){
        if(scars.size()==scarLimit){
            mark(g,scars.front(),-1);
            scars.erase(scars.begin());
        }
        scars.push_back({p,radius});mark(g,scars.back(),1);
    }
    int r=int(radius+3);
    for(int z=max(0,int(p.z)-r);z<=min(g.nav.H-1,int(p.z)+r);++z)
        for(int x=max(0,int(p.x)-r);x<=min(g.nav.W-1,int(p.x)+r);++x){
            int i=z*g.nav.W+x;
            float d=sq(g.nav.pos(i)-p);
            if(d<=(radius+2)*(radius+2)&&(!nuclear||d>radius*radius))ignite(g,i,source);
            if(d>radius*radius)continue;
            auto& tile=g.cover[i];
            if(!tile.spent){
                tile.spent=true;
                if(source&&!nuclear&&!tile.cleared)g.unseenClearings.push_back(i);
            }
            if(nuclear||!source)tile.cleared=true;
        }
}
void FieldState::spread(Game& g){
    if(g.career.sky(g.ticks,g.nav.seed)==2){flames.clear();return;}
    V windward=drift(g);
    // Snapshot the front. New flames cannot jump twice on the same tick.
    size_t before=flames.size();
    for(size_t n=0;n<before&&flames.size()<flameLimit;++n){
        auto fire=flames[n];
        if(fire.until-g.ticks>burnTicks-2*ticksPerSecond)continue;
        V p=g.nav.pos(fire.cell);
        int best=-1;float score=0;
        for(int z=max(0,int(p.z)-4);z<=min(g.nav.H-1,int(p.z)+4);++z)
            for(int x=max(0,int(p.x)-4);x<=min(g.nav.W-1,int(p.x)+4);++x){
                int i=z*g.nav.W+x;
                if(!g.cover[i].trees||g.cover[i].spent)continue;
                V delta=g.nav.pos(i)-p;
                float weight=dot(delta,windward)-.13f*sq(delta);
                if(sq(delta)<=16&&weight>score){score=weight;best=i;}
            }
        if(best>=0)ignite(g,best,fire.source);
    }
    for(auto& e:g.all)if(e.active()&&!e.plane()&&e.type().domain!=Sea){
        for(size_t n=0;n<before;++n)if(sq(g.nav.pos(flames[n].cell)-e.p)<6.25f){
            g.hit(e,7,flames[n].source);break;
        }
    }
}

// Breadth-first links give every connected truck one upstream provider.
// Never allow a disconnected cycle to supply itself.
void FieldState::supply(Game& g)const{
    vector<Entity*> sources,trucks;
    for(auto& e:g.all){
        e.suppliedBy=0;
        if(!e.up()||e.disabledUntil>g.ticks)continue;
        if(e.k==Depot&&!e.wet)sources.push_back(&e);
        else if(e.k==Truck)trucks.push_back(&e);
    }
    if(sources.empty()||trucks.empty())return;
    auto linked=[&](const Entity& a,const Entity& b,float range){
        if(a.side!=b.side||sq(a.p-b.p)>range*range)return false;
        const auto& labels=g.nav.regions[Land];
        int origin=labels[g.nav.cell(a.p)];
        return origin&&origin==labels[g.nav.cell(b.p)];
    };
    for(size_t n=0;n<sources.size();++n){
        auto& base=*sources[n];
        for(auto* truck:trucks)if(!truck->suppliedBy&&linked(base,*truck,linkRange)){
            truck->suppliedBy=base.id;
            sources.push_back(truck);
        }
    }
    for(auto& e:g.all)if(e.up()&&e.k!=Truck&&e.type().domain==Land&&e.type().damage)
        for(auto* truck:trucks)if(truck->suppliedBy&&linked(*truck,e,serviceRange)){
            e.suppliedBy=truck->id;break;
        }
}
void FieldState::step(Game& g){
    if(!fieldEnabled(g))return;
    bool expired=false;
    for(auto& s:spans)if(s.until&&s.until<=g.ticks){
        s.hp=s.until=0;expired=true;
    }
    if(expired){
        routes(g);fieldNotice(g,"Pontoon expired. Rebuild at the broken crossing.");
    }
    if(!flames.empty()){
        flames.erase(std::remove_if(flames.begin(),flames.end(),
            [&](auto& f){return f.until<=g.ticks;}),flames.end());
        if(g.ticks%ticksPerSecond==0)spread(g);
    }
    supply(g);
}
}
