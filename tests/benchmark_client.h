#pragma once
#include <iomanip>
#include <numeric>

namespace benchmark {
using Timer=std::chrono::steady_clock;
inline double ms(Timer::time_point start){
    return std::chrono::duration<double,std::milli>(Timer::now()-start).count();
}
struct Samples {
    vector<double> times;
    double mean()const{return std::accumulate(times.begin(),times.end(),0.)/times.size();}
    void report(std::ostream& out,const char* title){
        std::sort(times.begin(),times.end());
        size_t n=times.size();
        out<<title<<" ms   avg "<<mean()<<"   median "<<(times[(n-1)/2]+times[n/2])*.5
           <<"   p95 "<<times[(95*n-1)/100]<<"   p99 "<<times[(99*n-1)/100]<<"   max "<<times.back()<<"\n";
    }
};

// Present(0) on a hidden window can return before rendering completes.
// Wait for the native graphics work after each frame, including warmup.
struct Completion {
    ComPtr<ID3D11Query> event;
    Renderer& r;
    explicit Completion(Renderer& renderer):r(renderer){
        D3D11_QUERY_DESC desc{D3D11_QUERY_EVENT,0};
        check(r.device->CreateQuery(&desc,&event));
    }
    void wait(){
        r.ctx->End(event.Get());r.ctx->Flush();
        auto start=Timer::now();
        for(;;){
            auto status=r.ctx->GetData(event.Get(),nullptr,0,D3D11_ASYNC_GETDATA_DONOTFLUSH);
            if(status==S_OK)return;
            check(status);
            if(ms(start)>30000)throw std::runtime_error("Graphics completion timed out");
            SwitchToThread();
        }
    }
};
inline void hardware(std::ostream& out,Renderer& r){
    ComPtr<IDXGIDevice> device;
    ComPtr<IDXGIAdapter> adapter;
    DXGI_ADAPTER_DESC desc{};
    check(r.device.As(&device));check(device->GetAdapter(&adapter));check(adapter->GetDesc(&desc));
    char label[512]{};
    WideCharToMultiByte(CP_UTF8,0,desc.Description,-1,label,sizeof(label),nullptr,nullptr);
    SYSTEM_INFO info{};GetNativeSystemInfo(&info);
    MEMORYSTATUSEX ram{};ram.dwLength=sizeof(ram);GlobalMemoryStatusEx(&ram);
    out<<"D3D11 "<<(r.software?"WARP":"hardware")<<"   "<<label<<"   "<<info.dwNumberOfProcessors
       <<" logical processors   "<<(ram.ullTotalPhys>>20)<<" MiB RAM\n"
       <<FieldSettings::levels[r.quality]<<"   "<<r.samples<<"x MSAA   normal sight   effects on\n";
}
// Four fronts. Each commander brings 100 units, split between air,
// surface and the vehicles that can use the terrain at their spawn.
inline void deploy(Game& g){
    auto& nav=g.nav;
    const V fronts[]={nav.middle,nav.middle+V{-82,62},nav.middle+V{84,62},nav.middle+V{0,-95}};
    for(int wing=0;wing<4;++wing)for(int side:{0,1}){
        V base=nav.home(g.seat(side,wing));
        for(int n=0;n<10;++n){
            auto& plant=g.add(side,Power,base+V{float(n%5-2)*6,n<5?-9.f:9.f});
            plant.tier=3;plant.wing=wing;
        }
        for(int i=0;i<100;++i){
            float facing=side?-1.f:1.f;
            V at=fronts[wing]+V{-facing*(4+3*(i%10)),3.f*(i/10)-13.5f};
            int cell=nav.cell(at);
            Kind k=i%8==0?Jet:i%8==1?Gunship:
                nav.ok(cell,Land)?(i%7?Tank:Arty):nav.ok(cell,Sea)?(i%7?Boat:Cruiser):Raider;
            auto& e=g.add(side,k,at);e.wing=wing;
            g.command(e,fronts[wing]+V{facing*18,at.z-fronts[wing].z});
        }
    }
    g.economy();g.scan();
}
inline void forces(std::ostream& out,const Game& g){
    int living=0,seen=0,hidden=0;
    for(auto& e:g.all)if(e.up()&&trainedUnit(e.k)){
        ++living;
        if(e.side)(g.seen(e,0)==2?seen:hidden)++;
    }
    out<<"   live "<<living<<"   identified enemies "<<seen<<"   other enemies "<<hidden;
}
}

void App::benchmarkClient(){
    using namespace benchmark;
    std::ofstream out("build/benchmark.txt");
    out.exceptions(std::ios::failbit|std::ios::badbit);
    out<<std::fixed<<std::setprecision(3);
    out<<"Abner "<<ABNER_BUILD<<"   local battle benchmark\n";
    r.resize(1280,720,v);
    hardware(out,r);
    out<<"Verdant Delta Colossal   seed 4123   Medium   4 vs 4   800 initial troops   fixed HQ\n"
       <<"Hidden window. Frame includes injected pan, live update, HUD, Present(0) and a D3D completion wait.\n"
       <<"Camera CPU time ends after navigate(). Neither measure includes physical input or display latency.\n";
    Completion gpu(r);
    game.nav.load(MapId::Delta,4123,true);game.lineup(4);
    game.difficulty=Difficulty::Medium;game.stationary=true;
    game.bots[0]=false;game.bots[1]=true;
    bool baked=false;
    for(UINT width:{1280u,1920u})for(float span:{48.f,160.f,560.f}){
        menu=true;
        reset(MatchMode::Frontier,false,&colossalDefaults);
        deploy(game);
        if(!baked){r.bake(game);baked=true;}
        r.resize(width,width*9/16,v);r.bakeMap(v.area);
        menu=v.intro=false;v.span=span;v.center=game.nav.middle;v.adjust();
        clock=0;mouse={v.w*.5f,v.h*.5f};
        for(int i=0;i<4;++i){draw();gpu.wait();}
        out<<"\n"<<r.width<<"x"<<r.heightPx<<"   span "<<v.span;
        forces(out,game);out<<"\n";
        Samples frames,pan,simulation,scene,overlay,present,wait;
        int clamps=0,moved=0;
        size_t peakEffects=0;
        double previous=1000./60;
        auto start=Timer::now();
        while(frames.times.size()<360&&(frames.times.size()<30||ms(start)<3000)){
            float elapsed=min(.15f,float(previous*.001));
            if(previous>150)++clamps;
            V old=v.center;
            V input{(game.ticks/10)%2?-.4f:.4f,0};
            auto began=Timer::now();
            navigate(elapsed,input,false);
            double inputTime=ms(began);
            auto update=Timer::now();
            advance(elapsed);
            double updateTime=ms(update);
            FrameTimes parts;draw(&parts);
            scene.times.push_back(parts.scene);overlay.times.push_back(parts.hud);
            present.times.push_back(parts.present);
            auto stamp=Timer::now();
            gpu.wait();wait.times.push_back(ms(stamp));
            previous=ms(began);
            frames.times.push_back(previous);
            pan.times.push_back(inputTime);simulation.times.push_back(updateTime);
            moved+=sq(old-v.center)>0;
            peakEffects=max(peakEffects,game.fx.size());
        }
        out<<"Frames "<<frames.times.size()<<"   avg FPS "<<1000./frames.mean()
           <<"   camera changes "<<moved<<"   ticks "<<game.ticks<<"   elapsed clamps "<<clamps
           <<"   peak effects "<<peakEffects;
        forces(out,game);out<<"\n";
        frames.report(out,"Frame");
        simulation.report(out,"App update");
        pan.report(out,"Camera CPU");
        scene.report(out,"3D submit");
        overlay.report(out,"HUD submit");
        present.report(out,"Present");
        wait.report(out,"GPU wait");
        out.flush();
    }
    out<<"Complete\n";
}
