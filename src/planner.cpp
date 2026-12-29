#include "app.h"

namespace riven {
static Layout nextGrid(const Planner& book,V center){
    if(!book.layout.empty()){
        // The Add button puts subsequent groups below the existing plan.
        // Clicking the map instead gives full control over their position.
        float bottom=book.layout.front().p.z;
        float left=book.layout.front().p.x,right=left;
        for(auto& site:book.layout){
            bottom=max(bottom,site.p.z+footprint(site.k).z);
            left=min(left,site.p.x);right=max(right,site.p.x);
        }
        auto grid=buildingGrid(book.brush,book.quantity,{(left+right)*.5f,0},book.spaced);
        float offset=bottom+(book.spaced?8:0)+footprint(book.brush).z-grid.front().p.z;
        for(auto& site:grid)site.p.z+=offset;
        return grid;
    }
    return buildingGrid(book.brush,book.quantity,center,book.spaced);
}

static string gridError(const Layout& layout,const Layout& grid){
    if(grid.size()+layout.size()>maxLayout)return "Layout limit is "+std::to_string(maxLayout)+" sites";
    for(auto& site:grid)for(auto& other:layout)if(overlaps(site,other))return "Sites overlap";
    return {};
}

Entity* App::templateBuilder(){
    if(auto* e=first();e&&e->up()&&e->builds()&&!e->escort)return e;
    Entity* worker=nullptr;
    for(auto& e:game.all)if(!e.side&&e.up()&&e.k==Engineer&&!e.escort){
        if(e.wing||e.disabledUntil>game.ticks||e.partner)continue;
        if(!worker||(e.assist!=worker->assist?e.assist:e.orders.size()<worker->orders.size()))worker=&e;
    }
    if(!worker)if(auto* hq=game.find(0,HQ);hq&&hq->builds()&&!hq->escort)worker=hq;
    return worker;
}

void App::templateAction(int id){
    auto& book=planner;
    auto* e=first();
    if(id==OpenTemplates){
        if(book.open()){book={};return;}
        if(!e){
            e=templateBuilder();
            if(!e)e=game.find(0,HQ);
            if(!e)return;
            selected={e->id};
        }
        id=!build&&!producers().empty()&&(e->k!=HQ||!templateBuilder())?UnitTab:BaseTab;
    }
    if(!e)return;
    if(id==BaseTab||id==UnitTab){
        build=idleOpen=false;ghost=-1;drag=None;
        book={};book.owner=e->id;
        if(id==UnitTab&&!producers().empty()){
            book.page=Page::Units;
            int line=recipeIndex(e->k);
            book.mix=library.batches[line];
            if(e->k==Field||e->k==Yard)
                book.cargo=book.mix[loadedSlot(e->k)]?library.batchCargo[line]:library.loadouts[line];
            // The flight deck shares the standard air wing. Tempest and
            // loaded drops are airfield-only options.
            if(e->k==Leviathan)std::fill(book.mix.begin()+4,book.mix.end(),0);
            if(!recipeTotal(book.mix))book.mix=presetBatch(e->k);
        }else book.page=Page::Bases;
        return;
    }
    if(id==BuildAllOre){
        if(!((book.automatic()&&book.brush==Mine&&e->id==book.owner)||(build&&ghost==Mine)))return;
        if(e->k!=Engineer||e->partner){notify("Select an unpaired hover engineer");return;}
        V origin=e->orders.empty()?e->p:e->orders.back().p;
        auto sites=freeDeposits(game,*e,origin,int(game.seams.size()));
        if(sites.empty()){notify("No open deposits. Built and queued sites are skipped.");return;}
        // Follow a nearby seam from each stop instead of zigzagging back across the HQ.
        int depositCount=int(sites.size());
        int slots=maxBuilderOrders-int(e->orders.size());
        if(slots<=0){notify("Builder queue full. Choose another engineer.");return;}
        for(int i=1;i<min(depositCount,slots);++i){
            V p=sites[i-1].p;
            auto next=std::min_element(sites.begin()+i,sites.end(),[&](auto& a,auto& b){
                return sq(a.p-p)<sq(b.p-p);
            });
            std::iter_swap(sites.begin()+i,next);
        }
        if(depositCount>slots)sites.resize(slots);
        if(auto why=game.stamp(*e,sites,true,true,false,!(book.automatic()?book.crew:e->assist));!why.empty()){notify(why);return;}
        message=std::to_string(sites.size())+" of "+std::to_string(depositCount)+" extractors queued. "+
            (depositCount>slots?"Queue full. Use another engineer for the rest.":"Engineers build as metal arrives.");
        book={};build=false;ghost=-1;preview.clear();issue.clear();notice=4;audio(1);return;
    }
    if(!book.open()||e->id!=book.owner)return;
    if(book.page==Page::Stamp&&id==FitSites){book.fit=!book.fit;return;}
    if((book.page==Page::Stamp||book.automatic())&&id==CrewStamp&&e->k==Engineer&&!e->partner){book.crew=!book.crew;return;}
    if(book.page==Page::Units){
        if(producers().empty())return;
        int total=recipeTotal(book.mix);
        if(id>=AddProduct&&id<AddProduct+menuSlots(e->k)){
            int i=id-AddProduct;
            if(total>=30){notify("A batch holds up to 30 units");return;}
            if(flagship(menuOrder(e->k,i))&&book.mix[i]){notify("One flagship per batch. Queue again for another factory slot.");return;}
            ++book.mix[i];
        }else if(id>=SubProduct&&id<SubProduct+menuSlots(e->k)){
            int& count=book.mix[id-SubProduct];
            count=max(0,count-1);
        }else if(id==DefaultBatch)book.mix=presetBatch(e->k);
        else if(id==ClearBatch)book.mix={};
        else if(id==SaveBatch){
            if(!total){notify("Add a unit before saving");return;}
            int line=recipeIndex(e->k);
            library.batches[line]=book.mix;
            library.batchCargo[line]=(e->k==Field||e->k==Yard)&&book.mix[loadedSlot(e->k)]?book.cargo:Cargo{};
            saveLibrary("Saved this production mix for future matches");
        }else if(id==SendBatch){
            if(!total){notify("Add a unit before choosing a destination");return;}
            book.dispatch=!book.dispatch;
        }else if(id==PrintBatch){
            auto result=queueRecipe(game,selected,book.mix,nullptr,book.cargo);
            if(!result.error.empty())notify(result.error);
            else{
                book.dispatch=false;
                message=std::to_string(result.added)+" queued. Jobs start as metal and power become available.";
                notice=3;audio(1);
            }
        }
        return;
    }
    if(book.page==Page::Bases){
        if(id>=NewBase&&id<NewBase+3){
            book.slot=3+id-NewBase;book.layout.clear();book.page=Page::Draft;
            return;
        }
        if(id<PickBase||id>=PickBase+6)return;
        auto* builder=templateBuilder();
        if(!builder){notify("Train a hover engineer at the HQ to stamp a layout.");return;}
        book.slot=id-PickBase;
        book.layout=book.slot<3?presetBase(book.slot):library.bases[book.slot-3];
        if(book.layout.empty())return;
        selected={builder->id};book.owner=builder->id;book.page=Page::Stamp;
        book.crew=builder->k==Engineer&&builder->assist&&!builder->partner;
        return;
    }
    if(!book.drafting()&&!book.automatic())return;
    if(id>=GridOne&&id<=AddGrid){
        if(!book.automatic())book.page=Page::Draft;
        book.typing=false;
        const int counts[]={1,4,20,50};
        if(id<=GridFifty)book.quantity=counts[id-GridOne];
        else if(id==GridLess||id==GridMore)book.quantity=clamp(book.quantity+(id==GridLess?-1:1),1,maxLayout);
        else if(id==GridSpacing)book.spaced=!book.spaced;
        else if(book.automatic())printLayout(false);
        else{
            auto grid=nextGrid(book,v.center);
            if(auto why=gridError(book.layout,grid);!why.empty()){notify(why);return;}
            book.appendGrid(grid);
        }
    }else if(id>=PlanKind+(book.automatic()?Mine:Power)&&id<=PlanKind+ShieldHub){
        if(!book.automatic())book.page=Page::Draft;
        book.brush=Kind(id-PlanKind);book.typing=false;
    }else if(id==UndoSite){
        book.page=Page::Draft;
        if(!book.undo.empty()){
            book.layout.resize(book.undo.back());book.undo.pop_back();
        }else if(!book.layout.empty())book.layout.pop_back();
    }else if(id==CopyArea){
        book.page=book.page==Page::Copy?Page::Draft:Page::Copy;
    }else if(id==SaveBase){
        if(book.layout.empty()){notify("Click Add or place the grid on the map before saving.");return;}
        int slot=book.slot;
        library.bases[slot-3]=centerLayout(book.layout);
        string name=book.name();
        templateAction(BaseTab);
        saveLibrary(name+" saved. Choose it to stamp a copy.");
    }
}

void App::dispatchBatch(int beacon){
    V pos=beacon>=0?game.beacons[beacon].p:v.mini().has(mouse)?v.miniWorld(mouse):v.world(mouse);
    Order destination{pos,0,false,beacon};
    auto result=queueRecipe(game,selected,planner.mix,&destination,planner.cargo);
    if(!result.error.empty()){notify(result.error);return;}
    ping=pos;pingTime=1;
    message="Group "+std::to_string(game.waves.back().id)+" will leave for "+
        (beacon>=0?"base "+string(1,char('A'+beacon)):"the marker")+" when all "+
        std::to_string(result.added)+" are built.";
    planner={};notice=4;audio(1);
}

string App::placeOrResume(Entity& worker,V& at,bool commit,bool append){
    resuming=0;
    if(placingPulse())return game.placePulse(worker,at,commit,append);
    Kind kind=Kind(ghost);
    if(worker.k==Engineer&&worker.up()&&!worker.escort){
        V size=footprint(kind);
        // At a low camera angle the visible top can extend outside its ground footprint.
        auto* hit=pick(mouse,true);
        if(hit&&hit->k==kind&&hit->progress<1)at=hit->p;
        for(auto& site:game.all){
            if(site.k!=kind||site.side!=worker.side||!site.active()||site.progress>=1)continue;
            V d=at-site.p;
            if(fabsf(d.x)>=size.x||fabsf(d.z)>=size.z)continue;
            at=site.p;resuming=site.id;
            if(game.siteBuilder(site))return "Builder already assigned";
            // Preserve existing construction just like a new B-menu order.
            if(std::any_of(worker.orders.begin(),worker.orders.end(),[](auto& o){return o.construction;}))append=true;
            if(append&&worker.orders.size()>=maxBuilderOrders)return "Builder queue full";
            if(commit){
                if(!game.command(worker,at,append,site.id))return "Engineer unavailable";
                worker.orders.back().autoBuild=worker.assist&&!worker.partner;
            }
            return {};
        }
    }
    return game.place(worker,kind,at,commit,append,worker.assist&&!worker.partner);
}
void App::updatePreview(){
    preview.clear();issue.clear();resuming=0;
    auto* e=first();
    if(!e||menu)return;
    V at=v.world(mouse);
    if(ghost>=0){
        issue=placeOrResume(*e,at,false,queueMode);
        if(!resuming&&!placingPulse())preview.push_back({Kind(ghost),at});
        return;
    }
    if(planner.automatic()){
        bool home=mouse.z>=v.h-View::bottom-Planner::bar||mouse.z<View::top||v.mini().has(mouse);
        if(home){
            auto* hq=game.find(e->side,HQ);
            if(!hq&&planner.brush!=Mine){issue="No HQ. Click a map location.";return;}
            at=hq?hq->p:e->p;
        }
        if(planner.brush==Mine){
            preview=freeDeposits(game,*e,at,int(game.seams.size()));
            planner.deposits=int(preview.size());
            int count=min(planner.quantity,maxBuilderOrders-int(e->orders.size()));
            if(preview.empty())issue="No open deposits. Built and queued sites are skipped.";
            else if(count<=0){preview.clear();issue="Builder queue full. Choose another engineer.";}
            else if(int(preview.size())>count)preview.resize(count);
            return;
        }
        preview=autoSites(game,*e,planner.brush,planner.quantity,at,planner.spaced);
        if(int(preview.size())!=planner.quantity){
            issue="Found "+std::to_string(preview.size())+" of "+std::to_string(planner.quantity)+
                " sites"+(home?" near HQ":"");
        }else issue=game.stamp(*e,preview,false,true);
    }else if(planner.page==Page::Stamp){
        planner.shifted=0;
        if(mouse.z<View::top||mouse.z>=v.h-View::bottom||v.mini().has(mouse))return;
        preview=locateLayout(planner.layout,at);
        if(planner.fit)planner.shifted=fitNearby(game,*e,preview);
        issue=game.stamp(*e,preview,false,planner.crew);
    }else if(planner.drafting()){
        preview=planner.layout;
        if(planner.page==Page::Copy||mouse.z<View::top||v.mini().has(mouse))return;
        bool bar=mouse.z>=v.h-View::bottom-Planner::bar;
        if(bar&&(mouse.z>=v.h-View::bottom||mouse.x<253))return;
        auto grid=bar?nextGrid(planner,v.center):buildingGrid(planner.brush,planner.quantity,at,planner.spaced);
        if(grid.size()==1&&!preview.empty()&&grid[0].k==preview.back().k&&sq(grid[0].p-preview.back().p)==0)return;
        issue=gridError(preview,grid);
        preview.insert(preview.end(),grid.begin(),grid.end());
    }
}

void App::printLayout(bool again){
    if(!first()||first()->id!=planner.owner)return;
    updatePreview();
    if(!issue.empty()){notify(issue);return;}
    if(planner.page==Page::Draft){
        if(preview.size()>planner.layout.size())planner.appendGrid(Layout(preview.begin()+planner.layout.size(),preview.end()));
        notice=0;audio(0);return;
    }
    if(planner.page!=Page::Stamp&&!planner.automatic())return;
    bool shared=planner.crew;
    if(auto why=game.stamp(*first(),preview,true,planner.automatic()||shared,false,!shared);!why.empty()){notify(why);return;}
    message=std::to_string(preview.size())+(preview.size()==1?" site":" sites")+
        (shared?" queued. Engineers start each site as metal arrives.":" queued. The builder pays for each site when ready.");
    if(planner.automatic()&&planner.brush==Mine&&int(preview.size())<planner.quantity)
        message=std::to_string(preview.size())+" of "+std::to_string(planner.quantity)+" queued. "+
            (planner.deposits>int(preview.size())?"Builder queue full.":"All open deposits assigned.");
    if(planner.automatic()&&mouse.z>=v.h-View::bottom-Planner::bar)v.focus(preview.front().p);
    notice=3;audio(1);
    if(!again)planner={};
}

void App::copyBuildings(Rect area){
    Layout copy;
    auto include=[&](Kind k,V p){
        if(k>=Power&&k<=ShieldHub&&area.has(v.screen(p,game.nav.height(p))))copy.push_back({k,p});
    };
    for(auto& e:game.all)if(!e.side&&e.hp>0){
        include(e.k,e.p);
        if(e.hasBuildOrders())for(auto& order:e.orders)include(order.planned,order.p);
    }
    if(copy.empty()){notify("Drag around your buildings. HQs and extractors stay in place.");return;}
    if(copy.size()>maxLayout){notify("Choose an area with up to "+std::to_string(maxLayout)+" buildings");return;}
    planner.undo.clear();planner.quantity=1;
    planner.layout=std::move(copy);
    planner.page=Page::Draft;
    notice=0;audio(0);
}
}
