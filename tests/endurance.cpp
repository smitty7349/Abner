#include "game.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>

using namespace riven;

// Optional solo-start diagnostic, separate from the full-duration sweep.
// Sample all eight seats before anybody moves, then every two minutes.
static void opening(Game& g,int trial){
    std::puts("trial,minutes,seat,x,z,land_near,land_other,nearby_posts,extractors,reactors,fields,yards,cores,grid,metal,units,kills,landings,orders,posts,points");
    for(int t=0;t<=12*60*ticksPerSecond;t++){
        if(t)g.step();
        if(t%(2*60*ticksPerSecond))continue;
        for(int s=0;s<g.players;s++){
            V base=g.nav.home(s);
            const auto& bank=g.team[s];
            int built[MeshCount]={},posts=0,localLand=0,otherLand=0,nearby=0,orders=0;
            for(const auto& b:g.beacons){
                bool local=dist(b.p,base)<=320;
                nearby+=local;
                if(g.access(Tank,base,b.p,Beacon::radius)==Access::Direct){
                    if(local)++localLand;else ++otherLand;
                }
                posts+=b.owner==s;
            }
            for(const auto& e:g.all)if(e.side==s&&e.up()){
                ++built[e.k];
                orders+=trainedUnit(e.k)&&!e.orders.empty()&&e.orders.front().beacon>=0;
            }
            std::printf("%d,%d,%d,%.0f,%.0f,%d,%d,%d,%d,%d,%d,%d,%d,%d,%.0f,%d,%d,%d,%d,%d,%d\n",
                trial,t/(60*ticksPerSecond),s,base.x,base.z,localLand,otherLand,nearby,
                built[Mine],built[Power],built[Field],built[Yard],built[Core],int(bank.cap),float(bank.metal),
                bank.units,g.armies[s].combat.kills,g.armies[s].landings,orders,posts,bank.outpostTicks/ticksPerSecond);
        }
    }
}

// Each process runs an unabridged, normal-pace eight-seat match without the renderer.
// Supply 0..107 for 12 maps x 3 team setups x 3 seeds. Vary the HQ with the seed.
int main(int argc,char** argv){
    bool diagnostic=argc==3&&string(argv[2])=="--opening";
    if(!diagnostic&&argc!=2)return 2;
    int trial=std::atoi(argv[1]);
    if(trial<0||trial>=108)return 2;
    vector<int> maps;
    for(int i=0;i<mapCount;++i)if(battlefields[i].frontier)maps.push_back(i);
    if(maps.size()!=12)return 3;
    Game g;
    const int seeds[]={4123,76325,901433};
    int series=trial/36,mode=trial/12%3;
    g.stationary=series!=1;
    g.nav.load(MapId(maps[trial%12]),seeds[series],true);
    g.difficulty=Difficulty::Medium;
    g.lineup(4+mode);g.bots[0]=true;
    g.reset(MatchMode::Frontier,colossalDefaults);
    if(g.all.size()!=8||g.players*g.teamSize()!=8||g.beacons.size()!=20||g.rules.minutes!=40)return 4;
    for(int i=0;i<g.players;++i)if(!g.bots[i])return 5;
    if(series==2)g.convoy.start();
    if(diagnostic){
        if(g.players!=8)return 2;
        opening(g,trial);
        return 0;
    }
    int peak=0,peakAt=0,lead=-1,lastLead=0,changes=0,decided=0,firstLoss=0,late=0,experiments=0;
    vector<double> times;times.reserve(48000);
    int end=g.rules.minutes*60*ticksPerSecond;
    for(int tick=1;tick<=end&&g.winner<0;++tick){
        auto start=std::chrono::steady_clock::now();
        g.step();
        times.push_back(std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count());
        late+=times.back()>50;
        int army=0,top=-1,second=-1,owner=-1;
        for(int i=0;i<g.players;++i){
            const auto& t=g.team[i];army+=t.units;
            if(!(t.metal>=-.01f)||t.cap<0||t.load<0||t.units<0)return 6;
            int points=t.outpostTicks;
            if(points>top){second=top;top=points;owner=i;}
            else if(points>second)second=points;
            if(!firstLoss&&g.armies[i].combat.kills)firstLoss=tick;
        }
        if(top>second&&lead!=owner){changes+=lead>=0;lead=owner;lastLead=tick;}
        if(!decided&&top-second>int(g.beacons.size())*2*(end-tick))decided=tick;
        if(army>peak){peak=army;peakAt=tick;}
        if(tick%20==0){
            int n=0;
            for(const auto& e:g.all)if(e.up()&&e.mobile()&&e.experimental)++n;
            experiments=max(experiments,n);
        }
    }
    if(g.ticks!=end||g.winner<0)return 7;
    int top=0,leaders=0,landings=0;
    for(int s=0;s<g.players;++s){
        auto& t=g.team[s];
        int check=t.bonusTicks;
        for(auto n:t.byOutpost)check+=n;
        if(check!=t.outpostTicks)return 8;
        top=max(top,check);
        landings+=g.armies[s].landings;
    }
    for(int i=0;i<g.players;++i)leaders+=g.team[i].outpostTicks==top;
    if(!top||(leaders>1?g.winner!=g.drawCode():g.winner!=lead))return 9;
    std::sort(times.begin(),times.end());
    std::printf("%d,%s,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%.2f,%.2f,%d\n",
        trial,g.nav.name(),seeds[series],g.stationary?1:0,g.convoy.enabled?1:0,g.players,g.ticks,peak,peakAt,
        firstLoss,changes,lastLead,decided,landings,experiments,g.winner,top,g.convoy.escorted,
        times[times.size()*99/100],times.back(),late);
}
