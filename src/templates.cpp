#ifdef _WIN32
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif
#include "templates.h"
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <limits>
#include <sstream>

namespace riven {
Layout presetBase(int index){
    switch(index){
    case 0:return {{Power,{-6,-6}},{Power,{6,-6}},{Power,{6,6}},{Power,{-6,6}}};
    case 1:return {{Power,{-4,-4}},{Factory,{4,-4}},{Depot,{4,4}},{Radar,{-4,4}}};
    case 2:return {{Power,{-4,4}},{ShieldHub,{4,4}},{Turret,{3,-3}},{Flak,{-4,-4}}};
    default:return {};
    }
}

// Translate the whole group in build cells. This keeps the odd offsets of
// turrets, airfields and other odd-width footprints intact.
static V buildCell(V p){return {2*roundf(p.x*.5f),2*roundf(p.z*.5f)};}

Layout centerLayout(Layout sites){
    if(sites.empty())return {};
    V lo=sites.front().p,hi=lo;
    for(auto& site:sites){
        lo={min(lo.x,site.p.x),min(lo.z,site.p.z)};
        hi={max(hi.x,site.p.x),max(hi.z,site.p.z)};
    }
    V center=buildCell((lo+hi)*.5f);
    for(auto& site:sites)site.p=site.p-center;
    return sites;
}

Layout locateLayout(const Layout& layout,V target){
    Layout sites=layout;
    V offset=buildCell(target);
    for(auto& site:sites)site.p+=offset;
    return sites;
}

Layout buildingGrid(Kind kind,int count,V center,bool spaced){
    if(kind<Power||kind>ShieldHub||count<1||count>maxLayout)return {};
    int columns=int(ceilf(sqrtf(float(count)))),rows=(count+columns-1)/columns;
    V step=footprint(kind)*2+(spaced?V{8,8}:V{});
    V start=snapSite(kind,center-V{step.x*(columns-1),step.z*(rows-1)}*.5f);
    Layout result;
    // Alternate direction so the engineer starts each row at the near end.
    for(int i=0;i<count;++i){
        int row=i/columns,col=i%columns;
        if(row%2)col=columns-1-col;
        result.push_back({kind,start+V{step.x*col,step.z*row}});
    }
    return result;
}

Layout freeDeposits(const Game& game,const Entity& engineer,V center,int limit){
    if(limit<=0||engineer.k!=Engineer||!engineer.up()||engineer.partner||engineer.escort||
        engineer.reboot>0||!(center.x>=0&&center.x<=game.nav.W&&center.z>=0&&center.z<=game.nav.H))return {};
    vector<V> ore=game.seams;
    std::stable_sort(ore.begin(),ore.end(),[&](V a,V b){return sq(a-center)<sq(b-center);});
    Layout sites;
    for(V p:ore){
        if(!game.checkSite(engineer,Mine,p,true).empty())continue;
        PlannedSite site{Mine,p};
        if(std::any_of(sites.begin(),sites.end(),[&](auto& s){return overlaps(s,site);}))continue;
        if(game.access(Engineer,engineer.p,p,5.9f)!=Access::Direct)continue;
        sites.push_back(site);
        if(int(sites.size())==limit)break;
    }
    return sites;
}

Layout autoSites(const Game& game,const Entity& engineer,Kind kind,int count,V center,bool spaced){
    bool hqReactor=engineer.fixed&&kind==Power&&count==1;
    if(kind<Mine||kind>ShieldHub||count<1||count>maxLayout||(!engineer.builds()&&!hqReactor)||
       !engineer.up()||engineer.escort||engineer.reboot>0)return {};
    if(!(center.x>=0&&center.x<=game.nav.W&&center.z>=0&&center.z<=game.nav.H))return {};
    Layout sites;
    sites.reserve(count);
    V spacing=footprint(kind)*2;
    if(spaced&&kind!=Mine)spacing+=V{8,8};
    // Leave space for a walking HQ even though ordinary placement lets it move aside.
    vector<V> headquarters;
    for(auto& e:game.all)if(e.k==HQ&&!e.fixed&&e.active()&&e.side==engineer.side)headquarters.push_back(e.p);
    vector<V> candidates;
    auto takeNearest=[&](){
        std::stable_sort(candidates.begin(),candidates.end(),[&](V a,V b){return sq(a-center)<sq(b-center);});
        for(V p:candidates){
            if(std::any_of(headquarters.begin(),headquarters.end(),[&](V q){return overlaps({kind,p},{HQ,q});}))continue;
            if(std::any_of(sites.begin(),sites.end(),[&](auto& site){
                return fabsf(p.x-site.p.x)<spacing.x&&fabsf(p.z-site.p.z)<spacing.z;
            }))continue;
            if(!game.checkSite(engineer,kind,p,true).empty())continue;
            sites.push_back({kind,p});
            if(int(sites.size())==count)break;
        }
    };
    if(kind==Mine){
        for(V p:game.seams)if(sq(p-center)<=autoSiteRadius*autoSiteRadius)candidates.push_back(p);
        takeNearest();
        return sites;
    }
    // Scan the full build grid in expanding rings. A small order usually only
    // needs the inner ring, even when the cursor is on an existing building.
    V origin=snapSite(kind,center);
    int previous=-1;
    for(int radius:{8,16,32,autoSiteRadius}){
        candidates.clear();
        for(int z=-radius;z<=radius;z+=2)for(int x=-radius;x<=radius;x+=2){
            V p=origin+V{float(x),float(z)};
            float distance=sq(p-center);
            if(distance>previous&&distance<=radius*radius)candidates.push_back(p);
        }
        takeNearest();
        if(int(sites.size())==count)break;
        previous=radius*radius;
    }
    return sites;
}

int fitNearby(const Game& game,const Entity& builder,Layout& sites){
    // Always retain legal footprints. Only try alternate cells for obstructed
    // ones, without changing the saved template or the order of construction.
    Layout taken;
    vector<size_t> blocked;
    for(size_t i=0;i<sites.size();++i){
        auto site=sites[i];
        if(game.checkSite(builder,site.k,site.p,true).empty())taken.push_back(site);
        else blocked.push_back(i);
    }
    if(taken.empty()||blocked.empty())return 0;
    Layout fitted=sites;
    for(auto i:blocked){
        bool found=false;
        for(int r=2;r<=12&&!found;r+=2){
            for(int z=-r;z<=r&&!found;z+=2)for(int x=-r;x<=r;x+=2){
                if(abs(x)!=r&&abs(z)!=r)continue;
                PlannedSite test{sites[i].k,sites[i].p+V{float(x),float(z)}};
                if(std::any_of(taken.begin(),taken.end(),[&](auto s){return overlaps(s,test);}))continue;
                if(!game.checkSite(builder,test.k,test.p,true).empty())continue;
                fitted[i]=test;taken.push_back(test);
                found=true;break;
            }
        }
        if(!found)return 0;
    }
    sites.swap(fitted);
    return int(blocked.size());
}

int recipeIndex(Kind k){
    switch(k){
    case HQ:return 0;
    case Factory:return 1;
    case Yard:return 2;
    case Field:case Leviathan:return 3;
    default:return -1;
    }
}

Recipe presetBatch(Kind k){
    switch(k){
    case HQ:return {4};
    case Factory:return {1,2,1,0,1};
    case Yard:return {3,1};
    case Field:case Leviathan:return {1,1,2};
    default:return {};
    }
}

int recipeTotal(const Recipe& recipe){
    int total=0;
    for(int n:recipe){
        if(n<0||n>std::numeric_limits<int>::max()-total)return -1;
        total+=n;
    }
    return total;
}

static bool validRecipe(Kind k,const Recipe& recipe){
    int total=recipeTotal(recipe);
    if(total<0||total>30)return false;
    for(int i=0;i<menuSlots(k);++i)if(recipe[i]>1&&flagship(menuOrder(k,i)))return false;
    for(int i=menuSlots(k);i<int(recipe.size());++i)if(recipe[i])return false;
    return true;
}

static bool validLoadout(Kind line,const Cargo& cargo){
    return cargo.empty()||(line==Field&&validCargo(Ferry,cargo))||
                          (line==Yard&&validCargo(LandingShip,cargo));
}

static string planWave(Game& game,Wave& wave,const vector<int>& selected,const Recipe& recipe,const Cargo& cargo){
    auto& order=wave.order;
    if(order.focus||order.patrol||order.landing||order.pickup||order.construction||order.repair||order.planned!=MeshCount||
       order.beacon< -1||order.beacon>=int(game.beacons.size()))
        return "Choose a destination or a capture point";
    if(order.beacon>=0)order.p=game.beacons[order.beacon].p;
    if(!std::isfinite(order.p.x)||!std::isfinite(order.p.z))return "Invalid destination";
    const auto& first=*game.get(selected.front());
    Domain domain=first.k==Yard?Sea:first.k==Factory?Land:Hover;
    // A single land or water exit accommodates every kind in that producer's mix.
    wave.stage=domain==Land?game.nav.snapLand(first.p+V{0,-9},first.p):game.nav.snap(first.p+V{0,-9},domain);
    float radius=order.beacon>=0?Beacon::radius:0.f;
    for(int i=0;i<menuSlots(first.k);++i)if(recipe[i]){
        auto job=menuOrder(first.k,i,cargo);
        if(job.loaded&&game.access(Tank,radius?game.nav.home(0):order.p,order.p,radius)==Access::Blocked)
            return "Loaded transports need dry land or an outpost with a landing site";
        Kind k=job.kind;
        if(game.access(k,wave.stage,order.p,radius)==Access::Blocked)
            return string(spec[k].name)+" cannot reach this destination";
        for(int id:selected){
            auto& site=*game.get(id);
            if(site.queue.size()>=30)continue;
            Access route=game.access(k,site.p,wave.stage);
            if(route==Access::Blocked||route==Access::Ferry)return "Select producers with a shared staging area";
        }
    }
    return {};
}

BatchResult queueRecipe(Game& game,const vector<int>& selected,const Recipe& recipe,
                        const Order* dispatch,const Cargo& cargo){
    Entity* available=nullptr;
    int space=0;
    Kind kind=MeshCount;
    for(auto it=selected.begin();it!=selected.end();++it){
        auto* site=game.get(*it);
        if(!site||site->experimental||site->side!=0||!site->up()||!producer(site->k)||
            (kind!=MeshCount&&site->k!=kind)||std::find(selected.begin(),it,*it)!=it)
            return {0,"Select completed producers of one type"};
        kind=site->k;
        if(site->queue.size()<30){
            available=site;
            space+=30-int(site->queue.size());
        }
    }
    if(selected.empty())return {0,"Select a producer"};
    if(!validRecipe(kind,recipe))return {0,"Invalid unit mix"};
    if(!validLoadout(kind,cargo))return {0,"Invalid passenger selection"};
    int total=recipeTotal(recipe);
    if(!total)return {0,"Add units to the mix"};
    if(!available||space<total)return {0,"Not enough free queue slots"};

    // Tech and flagship eligibility are shared by all producers of this type.
    // Check every requested slot before enqueueing can reserve metal or power.
    int slots=menuSlots(kind);
    for(int i=0;i<slots;++i)if(recipe[i]){
        auto job=menuOrder(kind,i,cargo);
        if(job.needsCore()&&!game.team[0].core)return {0,"Build a Tech Core first"};
        auto why=game.canEnqueue(*available,job.kind);
        if(!why.empty())return {0,why};
    }
    Wave wave;
    vector<int> previous;
    if(dispatch){
        wave.order=*dispatch;
        if(auto why=planWave(game,wave,selected,recipe,cargo);!why.empty())return {0,why};
        for(int id:selected)previous.push_back(int(game.get(id)->queue.size()));
    }
    // Each pass adds one of each remaining kind to the shortest queues.
    for(int pass=0;pass<*std::max_element(recipe.begin(),recipe.end());++pass)
        for(int i=0;i<slots;++i)if(recipe[i]>pass){
            auto job=menuOrder(kind,i,cargo);
            auto result=game.enqueueBatch(selected,job.kind,1,job.loaded,job.cargo);
            assert(result.added==1);
        }
    if(dispatch){
        // Record only the appended suffix. Earlier jobs, including identical
        // units, keep the producer's rally orders and never join the group.
        wave.id=++game.nextWave;
        wave.total=total;
        for(size_t i=0;i<selected.size();++i){
            int end=int(game.get(selected[i])->queue.size());
            for(int j=previous[i];j<end;++j)wave.slots.push_back({selected[i],j});
        }
        game.waves.push_back(std::move(wave));
        game.recordRally(dispatch->beacon);
    }
    return {total,{}};
}

static bool validTemplates(const Templates& data){
    for(auto& layout:data.bases){
        if(layout.size()>maxLayout)return false;
        for(size_t i=0;i<layout.size();++i){
            auto& site=layout[i];
            if(site.k<Power||site.k>ShieldHub)return false;
            V p=snapSite(site.k,site.p);
            if(!std::isfinite(p.x+p.z)||p.x!=site.p.x||p.z!=site.p.z||
                fabsf(p.x)>32767||fabsf(p.z)>32767)return false;
            for(size_t j=0;j<i;++j)if(overlaps(site,layout[j]))return false;
        }
    }
    for(Kind k:{HQ,Factory,Yard,Field}){
        int i=recipeIndex(k);
        if(!validRecipe(k,data.batches[i])||!validLoadout(k,data.loadouts[i])||
           !validLoadout(k,data.batchCargo[i]))return false;
    }
    return true;
}

void Templates::write(std::ostream& out) const{
    out<<"ABNER_TEMPLATES 4\n";
    for(auto& layout:bases){
        out<<layout.size()<<'\n';
        for(auto& site:layout)out<<int(site.k)<<' '<<site.p.x<<' '<<site.p.z<<'\n';
    }
    for(auto& batch:batches){
        for(int n:batch)out<<n<<' ';
        out<<'\n';
    }
    for(auto* list:{&loadouts,&batchCargo})for(auto& cargo:*list){
        out<<cargo.size();
        for(Kind k:cargo)out<<' '<<int(k);
        out<<'\n';
    }
}

bool Templates::read(std::istream& in){
    string header;
    int version;
    if(!(in>>std::setw(32)>>header>>version)||header!="ABNER_TEMPLATES"||(version<1||version>4))return false;
    Templates parsed;
    for(auto& layout:parsed.bases){
        int count;
        if(!(in>>count)||count<0||count>maxLayout)return false;
        for(int i=0;i<count;++i){
            // Grid coordinates are integral. Reject fractional data before it
            // can round to a valid site during conversion to a world position.
            int kind,x,z;
            if(!(in>>kind>>x>>z)||kind<Power||kind>ShieldHub)return false;
            layout.push_back({Kind(kind),{float(x),float(z)}});
        }
    }
    // Version 1 had five columns, before land factories could train a Behemoth.
    for(auto& batch:parsed.batches)for(size_t i=0;i<(version==1?5:version==2?6:batch.size());++i)
        if(!(in>>batch[i]))return false;
    // An old airfield mix retains its two tanks and two flak trucks.
    // The last naval column was reserved until custom loads were added.
    if(version<4&&parsed.batches[recipeIndex(Yard)][9])return false;
    if(version>=4)for(auto* list:{&parsed.loadouts,&parsed.batchCargo})for(auto& cargo:*list){
        int count;
        if(!(in>>count)||count<0||count>transportSeats(LandingShip))return false;
        for(int i=0;i<count;++i){
            int kind;
            if(!(in>>kind)||kind<Raider||kind>=MeshCount)return false;
            cargo.push_back(Kind(kind));
        }
    }
    in>>std::ws;
    if(in.bad()||!in.eof()||!validTemplates(parsed))return false;
    *this=std::move(parsed);
    return true;
}

#ifdef _WIN32
namespace fs=std::filesystem;
static fs::path templateFile(){
    std::wstring folder(32768,L'\0');
    DWORD length=GetEnvironmentVariableW(L"LOCALAPPDATA",folder.data(),DWORD(folder.size()));
    if(!length||length>=folder.size())return {};
    folder.resize(length);
    fs::path root(folder);
    if(!root.is_absolute())return {};
    return root/L"Abner"/L"templates.txt";
}

bool Templates::load(){
    auto path=templateFile();
    if(path.empty())return false;
    std::error_code error;
    if(fs::file_size(path,error)>16384||error)return false;
    std::ifstream file(path,std::ios::binary);
    return file&&read(file);
}

bool Templates::save() const{
    auto path=templateFile();
    if(path.empty()||!validTemplates(*this))return false;
    std::ostringstream out;
    write(out);
    if(!out)return false;
    auto data=out.str();
    std::error_code error;
    fs::create_directories(path.parent_path(),error);
    if(error)return false;
    // A sibling on the same volume can replace the last good file atomically.
    // CREATE_NEW keeps concurrent game instances from sharing a partial write.
    auto temp=path;
    temp+=L"."+std::to_wstring(GetCurrentProcessId())+L"."+std::to_wstring(GetTickCount64())+L".tmp";
    HANDLE file=CreateFileW(temp.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(file==INVALID_HANDLE_VALUE)return false;
    DWORD written=0;
    bool ok=WriteFile(file,data.data(),DWORD(data.size()),&written,nullptr)&&
            written==data.size()&&FlushFileBuffers(file);
    if(!CloseHandle(file))ok=false;
    if(ok&&MoveFileExW(temp.c_str(),path.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))return true;
    DeleteFileW(temp.c_str());
    return false;
}
#endif
}
