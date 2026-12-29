// Simulation regression tests. Each case owns its world, even when simulating
// multiple hotseat players. No client profile, tactical process or live save.
#include "atlas.h"
#include <algorithm>
#include <cassert>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>

using namespace empire;
namespace fs=std::filesystem;

namespace {
constexpr int home=starts[0],other=starts[1];
// Independent planar reference for the original movement and picking cases.
int distance(int a,int b){
    int dz=a/Cols-b/Cols,dx=a%Cols-b%Cols-a/Cols/2+b/Cols/2;
    return (abs(dx)+abs(dz)+abs(dx+dz))/2;
}
std::vector<int> nearTiles(int i){
    std::vector<int> r;r.reserve(6);
    for(int y=std::max(i/Cols-1,0);y<=std::min(Rows-1,i/Cols+1);++y)
        for(int x=std::max(i%Cols-1,0);x<=std::min(Cols-1,i%Cols+1);++x)
            if(distance(i,y*Cols+x)==1)r.push_back(y*Cols+x);
    return r;
}

World opening(int players=2,bool teams=false){
    World w;
    start(w,51703,0,players,players,teams,1);
    return w;
}
// Larger combat fixtures represent nations that already trained officers.
void trainOfficers(World& w,int side=0,int limit=12){
    auto& c=w.civ[side];
    c.officers=true;c.tech|=1<<Writing;
    if(limit>=9)c.tech|=(1<<Tools)|(1<<Steel);
    if(limit>=12)c.tech|=1<<Engines;
    assert(armyLimit(w,side)==limit);
}
void order(World& w,Action a,int i,int j=0){
    int before=w.ap;
    auto reason=act(w,a,i,j);
    if(!reason.empty())std::cerr<<"Order "<<a<<" ("<<i<<","<<j<<") failed: "<<reason<<std::endl;
    auto base=baseOrder(a);
    bool civic=base!=Research&&base!=Build&&base!=March&&base!=Assault&&base!=Delegate&&
               base!=Rally&&base!=MoveWorker&&base!=MoveSettler&&base!=Pave&&base!=Improve&&base!=Assist&&base!=Special&&base!=DeclineOffer;
    assert(reason.empty()&&w.ap==before-civic);
}
void blocked(World& w,Action a,int i,int j=0){
    int ap=w.ap,cash=w.civ[w.active].money;
    auto why=check(w,a,i,j);
    if(why.empty())std::cerr<<"Unexpectedly legal "<<a<<" ("<<i<<","<<j<<")"<<std::endl;
    assert(!why.empty()&&act(w,a,i,j)==why);
    assert(w.ap==ap&&w.civ[w.active].money==cash);
}
void ended(World& w,int side,Ending type){
    assert(w.winner==side&&w.ending==type&&goal(w,side,type)==100);
    int round=w.round,seat=w.active;
    advance(w);
    assert(w.round==round&&w.active==seat&&w.winner==side);
    blocked(w,Build,home,Fort);
}

void maps(){
    for(float zoom:{29.f,66.f,108.f}){
        Camera cam{-132.75f,512,zoom};
        for(int i=0;i<N;++i){
            auto p=center(cam,i);
            assert(pick(cam,p.x,p.y)==i&&pick(cam,p.x,p.y-.96f*zoom)==i);
            for(int j:nearTiles(i)){
                auto q=center(cam,j);
                assert(pick(cam,.49f*p.x+.51f*q.x,.49f*p.y+.51f*q.y)==j);
            }
        }
        assert(pick(cam,cam.x-2*zoom,cam.y)==-1);
    }
    for(int climate=0;climate<3;++climate)for(int seed=1;seed<=80;++seed){
        World w;
        start(w,seed,climate,4,1,false,1);
        World repeat=w;
        generate(repeat);
        std::vector<int> visit{home};
        bool seen[N]{};seen[home]=true;
        for(size_t z=0;z<visit.size();++z)for(int j:nearTiles(visit[z])){
            if(!seen[j]&&w.tiles[j].terrain!=6){visit.push_back(j);seen[j]=true;}
        }
        for(int i=0;i<N;++i){
            const Tile& t=w.tiles[i];
            assert(t.terrain==repeat.tiles[i].terrain&&t.resource==repeat.tiles[i].resource);
            assert(seen[i]==(t.terrain!=6));
        }
        for(int s=0;s<Players;++s){
            int f=starts[s];
            assert(capital(w,s)==f&&towns(w,s)==1&&land(w,s)==7&&visible(w,s,f));
            bool coast=false,iron=false,grain=false;
            for(int j:nearTiles(f)){
                auto& t=w.tiles[j];coast|=t.terrain==4;iron|=t.resource==2;grain|=t.resource==1;
            }
            assert(iron&&grain&&coast);
        }
    }
}

void openMarches(){
    int field=home+1;
    auto w=opening();
    trainOfficers(w,0,6);
    auto& city=w.tiles[home];auto& edge=w.tiles[field];
    city.veteran=2;city.ready=Ranger;
    order(w,March,home,field);
    assert(city.army==0&&city.owner==0&&city.workers==2&&!city.veteran&&city.ready==-1);
    assert(edge.army==4&&troops(edge,Ranger)==1&&troops(edge,Scout)==1&&edge.veteran==2);
    assert(readyCount(edge)==1&&readyCount(edge,Scout)==0&&readyCount(city,Worker)==2);
    blocked(w,March,home,field);
    order(w,MarchOne,field,home);assert(edge.army==3&&city.army==1);
    blocked(w,MarchReserve,field,home);
    advance(w);advance(w);
    order(w,MarchReserve,field,home);assert(edge.army==1&&city.army==3);
    blocked(w,MarchReserve,field,home);
    edge.veteran=1;edge.specialists={0,0,1,0};
    assert(act(w,March,field,home,Tank).empty()&&city.army==4&&troops(city,Tank)==1);
    assert(!edge.army&&!edge.veteran&&troops(edge,Tank)==0);

    // A breached, unguarded capital has no defensive roll.
    w=opening();
    auto& unguarded=w.tiles[home];auto& raider=w.tiles[field];
    unguarded.army=0;unguarded.specialists={};unguarded.built=1<<Fort;unguarded.wallLoss=1;
    unguarded.workers=1; // A capture must not replenish the founding crew.
    raider.owner=1;raider.seen|=34;unguarded.seen|=34;raider.veteran=1;w.active=1;
    auto rng=w.rng;
    auto f=forecast(w,field,home);
    assert(f.odds==100&&!f.defense);
    auto militia=forecast(w,field,home,-1,false,false,true);
    assert(militia.defense>0&&!unguarded.army&&w.rng==rng);
    unguarded.army=2;
    assert(forecast(w,field,home).odds==militia.odds);
    unguarded.guard=8;
    auto brace=forecast(w,field,home,-1,false,false,true);
    assert(unguarded.guard==8);
    unguarded.guard=10;
    assert(forecast(w,field,home).defense==brace.defense);
    unguarded.army=unguarded.guard=0;
    w.links[1][0].peace=1;blocked(w,Assault,field,home);w.links[1][0].peace=0;
    blocked(w,Delegate,field,home);
    order(w,Assault,field,home);
    assert(unguarded.owner==1&&unguarded.army==1&&unguarded.workers==1&&unguarded.pop==3);
    assert(unguarded.veteran==1&&w.rng==rng&&w.winner==1&&w.ending==Domination);

    w=opening();
    auto& base=w.tiles[home];auto& foe=w.tiles[field];
    foe.owner=1;w.links[0][1].trade=w.links[1][0].trade=4;
    battleResult(w,forecast(w,home,field,-1,false,true),true,100,0);
    assert(foe.army==1&&base.army==2&&foe.owner==0&&w.links[0][1].opinion==-22&&!w.links[1][0].trade);
    foe.owner=1;foe.moved={};
    battleResult(w,forecast(w,home,field,-1,true),true,100,0);
    assert(foe.army==1&&base.army==1);
    foe.owner=1;foe.moved={};base.veteran=2;
    battleResult(w,forecast(w,home,field),false,0,0);
    assert(!base.army&&!base.veteran&&foe.owner==1);
}

void unitTurns(){
    // Every opening guard and both workers can take a move even if civic
    // orders are gone. Arrivals cannot pull the home garrison along twice.
    auto w=opening();
    trainOfficers(w,0,9);
    auto& city=w.tiles[home];int field=home+1;
    const int budget=w.ap;
    for(int i=0;i<budget;++i)order(w,Workforce,home,i%2+1);
    assert(!w.ap);
    blocked(w,Muster,home);
    int guards=0;
    for(int n:nearTiles(home)){order(w,March,n,home);++guards;}
    assert(guards>budget&&city.army==3+guards&&readyCount(city)==3&&readyCount(city,Worker)==2);
    order(w,MoveWorker,home,field);blocked(w,MoveWorker,field,home);
    order(w,MoveWorker,home,field);blocked(w,MoveWorker,home,field);
    assert(w.tiles[field].workers==2&&!readyCount(w.tiles[field],Worker));
    order(w,MarchReserve,home,field);
    assert(city.army==guards&&!deployable(city)&&w.tiles[field].army==3&&!readyCount(w.tiles[field]));
    blocked(w,MarchOne,field,home);blocked(w,Rally,home);
    assert(!gather(w,home,{field},-1,true).moved&&!w.ap);
    advance(w);
    assert(w.active==1&&readyCount(w.tiles[other])==3);
    blocked(w,March,field,home);
    order(w,MarchOne,other,other+1);
    advance(w);
    assert(w.active==0&&w.ap==budget&&readyCount(city)==guards);
    assert(readyCount(w.tiles[field])==3&&readyCount(w.tiles[field],Worker)==2);

    // Holds suppress reminders but manual moves remain available. Newly
    // recruited troops of the same class should be used before held ones.
    auto split=opening();
    trainOfficers(split,0,6);
    auto& stack=split.tiles[home];
    assert(!holdPosition(split,other)&&!holdPosition(split,home,Tank)&&!holdPosition(split,N));
    assert(holdPosition(split,home)&&!readyCount(stack)&&deployable(stack)==3&&readyCount(stack,Worker)==2);
    assert(holdPosition(split,home,Scout)&&readyCount(stack)==1&&readyCount(stack,Ranger)==0);
    assert(holdPosition(split,home,Worker)&&!readyCount(stack,Worker));
    int raised=recruit(split,0);
    order(split,Muster,home);
    assert(readyCount(stack,Infantry)==raised);
    assert(act(split,MarchOne,home,field,Infantry).empty());
    assert(readyCount(stack,Infantry)==raised-1&&stack.held[Infantry]==1);
    assert(act(split,March,home,field,Ranger).empty()&&stack.held[Ranger]==0);
    assert(!deployable(split.tiles[field],Ranger)&&readyCount(split.tiles[field])==1);
    assert(act(split,March,home,field,Scout).empty()&&!holdPosition(split,home,Scout));
    order(split,MoveWorker,home,field);
    assert(stack.held[Worker]==1&&split.tiles[field].moved[Worker]==1);
    order(split,MoveWorker,home,field);
    assert(!stack.held[Worker]&&split.tiles[field].moved[Worker]==2);
    advance(split);advance(split);
    assert(readyCount(stack,Infantry)==raised&&readyCount(split.tiles[field],Scout)==1);

    auto crew=opening();
    crew.tiles[field].workers=1;
    crew.ap=0;
    order(crew,Pave,home,field);
    assert(readyCount(crew.tiles[home],Worker)==1&&readyCount(crew.tiles[field],Worker)==1);
    order(crew,MoveWorker,field,home);
    order(crew,MoveWorker,home,field);
    blocked(crew,MoveWorker,home,field);blocked(crew,MoveWorker,field,home);
    assert(crew.tiles[home].workers==1&&crew.tiles[field].workers==2);
}

void fortifiedGroups(){
    auto w=opening();
    auto& city=w.tiles[home];w.ap=0;
    assert(!fortifyGroup(w,other,Infantry)&&!fortifyGroup(w,home,Tank));
    assert(!fortifyGroup(w,home,Worker)&&!fortifyGroup(w,home,Settler));
    assert(holdPosition(w,home,Scout)&&fortifyGroup(w,home,Scout));
    assert(city.fortified==(1<<Scout)&&!city.held[Scout]&&!readyCount(city,Scout));
    assert(readyCount(city)==2&&deployable(city,Scout)==1&&!w.ap);
    assert(holdPosition(w,home,Ranger)&&readyCount(city)==1);
    advance(w);advance(w);
    assert(readyCount(city,Ranger)==1&&!readyCount(city,Scout)&&readyCount(city)==2);
    assert(fortifyGroup(w,home,-1)&&!readyCount(city)&&deployable(city)==3);
    assert(city.fortified==((1<<Infantry)|(1<<Scout)|(1<<Ranger))&&readyCount(city,Worker)==2);
    assert(fortifyGroup(w,home,-1)&&!city.fortified&&readyCount(city)==3);

    // Manual movement ends the standing order only for the departing class.
    assert(fortifyGroup(w,home,-1));
    assert(act(w,March,home,home+1,Scout).empty());
    assert(city.fortified==((1<<Infantry)|(1<<Ranger))&&!w.tiles[home+1].fortified);
    advance(w);advance(w);
    assert(!readyCount(city)&&readyCount(w.tiles[home+1],Scout)==1);
}
void workerTurns(){
    auto w=opening();
    auto& city=w.tiles[home];
    city.workers=1; // Track one worker's charges across movement.
    int east=home+1,west=home-1;
    auto& plot=w.tiles[east];plot.terrain=0;plot.resource=0;
    w.ap=0;
    assert(buildsLeft(city)==3&&readyCount(city,Worker)==1);
    assert(!act(w,Improve,home,Quarry,east).empty());
    assert(!act(w,Improve,home,Road,other).empty());
    assert(act(w,Improve,home,Crops,east).empty());
    assert(buildsLeft(city)==2&&readyCount(city,Worker)==1&&plot.improvement==Crops);
    order(w,MoveWorker,home,east);
    assert(buildsLeft(plot)==2&&!buildsLeft(city)&&!readyCount(plot,Worker));
    order(w,Improve,east,Road);
    assert(enqueue(w,home,Army).empty());blocked(w,Assist,east,home);
    order(w,Build,home,Farm);order(w,Assist,east,home);
    assert(city.works==3&&!buildsLeft(plot)&&!w.ap);
    blocked(w,Assist,east,home);
    blocked(w,MoveWorker,east,home);
    advance(w);advance(w);
    assert(buildsLeft(plot)==3&&readyCount(plot,Worker)==1);

    auto builder=opening();builder.ap=0;
    order(builder,Build,home,Farm);
    for(int i=0;i<6;++i)order(builder,Assist,home,home);
    assert(builder.tiles[home].works==18&&!buildsLeft(builder.tiles[home]));
    assert(builder.tiles[home].builds[0]==3&&builder.tiles[home].builds[1]==3);
    blocked(builder,Assist,home,home);
    assert(!act(builder,Improve,home,Road,west).empty());
    order(builder,MoveWorker,home,west);
    assert(!buildsLeft(builder.tiles[west]));

    // Joining a fresh worker must preserve the incoming worker's spent charges.
    auto merged=opening();
    merged.tiles[home].workers=1;
    merged.tiles[east].workers=1;
    assert(act(merged,Improve,home,Road,west).empty());
    order(merged,MoveWorker,home,east);
    assert(buildsLeft(merged.tiles[east])==5);
    order(merged,MoveWorker,east,home);
    assert(buildsLeft(merged.tiles[east])==2&&buildsLeft(merged.tiles[home])==3);

    // A worker can scout neutral land, buy its campsite and build on it.
    auto frontier=opening();
    int site=home+2;
    auto& camp=frontier.tiles[site];camp={};camp.seen=17;
    order(frontier,MoveWorker,home,site);
    assert(camp.owner<0&&camp.side()==0&&camp.workers==1&&buildsLeft(camp)==3);
    blocked(frontier,Improve,site,Road);
    order(frontier,BuyLand,site);order(frontier,Improve,site,Road);
    assert(camp.owner==0&&camp.road()&&buildsLeft(camp)==2&&frontier.ap==3);
}
void workerAutomation(){
    auto w=opening();
    int field=home+1;
    for(int i:nearTiles(home)){w.tiles[i].terrain=0;w.tiles[i].resource=0;}
    w.tiles[field].terrain=1;
    assert(!w.tiles[home].autoWorkers&&workerPlans(w).empty());
    assert(workerCity(w,home)==home&&workerCity(w,field)==home);
    assert(workerCity(w,other)==-1&&workerCity(w,-1)==-1);
    assert(!toggleWorkers(w,other).empty()&&!toggleWorkers(w,field).empty());
    assert(toggleWorkers(w,home).empty()&&w.tiles[home].autoWorkers);

    // A city always has both forestry and farm options. Previewing never
    // spends the worker, moves it, consumes orders or charges the treasury.
    for(int job=1;job<=4;++job){
        auto trial=w;
        order(trial,Workforce,home,job);
        trial.civ[0].money=8;
        const int goal=job==1?Crops:job==2?Sawmill:Road;
        auto list=workerPlans(trial),again=workerPlans(trial);
        assert(list.size()==1&&again.size()==1);
        auto plan=list.front();
        assert(plan.city==home&&plan.from==home&&distance(plan.to,home)==1&&plan.project==goal);
        assert(again.front().to==plan.to&&again.front().project==plan.project);
        assert(trial.ap==3&&trial.civ[0].money==8&&readyCount(trial.tiles[home],Worker)==2);
        assert(buildsLeft(trial.tiles[home])==6);
        assert(!trial.tiles[plan.to].improvement&&!trial.tiles[plan.to].workers);
        advance(trial);
        assert(trial.tiles[plan.to].improvement==goal&&trial.tiles[plan.to].workers+trial.tiles[home].workers==2);
        assert(workerPlans(trial).empty());
    }
    w.tiles[home].jobs=1;
    for(int stop=0;stop<4;++stop){
        auto trial=w;
        if(stop==0)trial.civ[0].money=7;
        if(stop==1)trial.tiles[home].workers=0;
        if(stop==2)assert(holdPosition(trial,home,Worker));
        if(stop==3)for(int i:nearTiles(home))trial.tiles[i].disaster=1;
        assert(workerPlans(trial).empty());
        int balance=trial.civ[0].money+income(trial,0).money;
        advance(trial);
        assert(trial.civ[0].money==balance);
        for(int i:nearTiles(home))assert(!trial.tiles[i].improvement);
    }
    auto remote=w;
    remote.tiles[home].workers=0;
    remote.tiles[home+7]={};remote.tiles[home+7].owner=0;remote.tiles[home+7].workers=1;
    auto frontier=workerPlans(remote);
    assert(workerCity(remote,home+7)==home&&!frontier.empty()&&frontier.front().to==home+7);
    advance(remote);
    assert(remote.tiles[home+7].district==home&&remote.tiles[home+7].road());
    auto repeated=w;
    repeated.tiles[home].workers=1; // One builder must take two turns to finish six farms.
    repeated.tiles[field].terrain=0;
    for(int n=1;n<=2;++n){
        repeated.ap=0;
        auto list=workerPlans(repeated);
        assert(list.size()==3);
        for(auto p:list)assert(p.project==Crops&&p.city==home&&distance(p.to,home)==1);
        assert(list[0].to!=list[1].to&&list[1].to!=list[2].to&&list[0].to!=list[2].to);
        int balance=repeated.civ[0].money+income(repeated,0).money-24;
        advance(repeated);
        assert(repeated.civ[0].money==balance);
        int farms=0;
        for(int i:nearTiles(home))farms+=repeated.tiles[i].improvement==Crops;
        assert(farms==3*n);
        advance(repeated);
    }
    auto help=w;
    for(int i:nearTiles(home)){help.tiles[i].improvement=Crops;help.tiles[i].paved=true;help.tiles[i].terrain=0;}
    order(help,Build,home,Farm);
    int baseWork=output(help,home).work;
    auto assistance=workerPlans(help);
    assert(assistance.size()==6);
    for(auto p:assistance)assert(p.city==home&&p.project==NoWork);
    advance(help);
    assert(help.tiles[home].works==baseWork+18);

    // Both districts get priority locally before spare workers help elsewhere.
    int town=home+3;
    auto& second=w.tiles[town];second={};second.owner=0;second.pop=2;second.seen=17;
    auto& plot=w.tiles[town-1];plot={};plot.owner=0;plot.workers=1;plot.seen=17;
    assert(workerCity(w,town)==town&&workerCity(w,town-1)==town&&workerCity(w,field)==home);
    assert(toggleWorkers(w,town-1).empty()&&second.autoWorkers);
    assert(toggleWorkers(w,town).empty()&&!second.autoWorkers&&w.tiles[home].autoWorkers);
    assert(toggleWorkers(w,town).empty());
    w.ap=0;w.civ[0].money=80;
    auto both=workerPlans(w);
    int firstCount=0,secondCount=0;
    for(auto p:both){
        assert(workerCity(w,p.to)==p.city);
        firstCount+=p.city==home;secondCount+=p.city==town;
    }
    assert(firstCount>=6&&secondCount==2&&firstCount+secondCount==9);
    w.civ[0].money=16;assert(workerPlans(w).size()==2);
    w.civ[0].money=8;assert(workerPlans(w).size()==1);
}

void groupOrders(){
    auto w=opening();w.ap=1;w.civ[0].money=0;
    trainOfficers(w,0,9);
    auto& target=w.tiles[home];target.army=3;target.specialists={};
    std::vector<int> sources={home+1,home+2,home+3,home+4,home+Cols+2,home+Cols+3};
    for(int i:sources){auto& t=w.tiles[i];t={};t.seen=17;t.owner=0;t.army=1;}
    w.tiles[home+3].workers=1;
    auto batch=sources;batch.insert(batch.end(),{home,home+1,other,-1,N,home+6});
    auto& distantForce=w.tiles[home+6];distantForce={};distantForce.owner=0;distantForce.army=1;distantForce.seen=17;
    auto preview=gather(w,home,batch,Infantry,false);
    assert(preview.moved==6&&preview.skipped==1&&preview.exposed==6&&preview.stack.army==9);
    assert(w.ap==1&&target.army==3&&w.tiles[home+1].army==1);
    auto freeMove=w;freeMove.ap=0;
    assert(gather(freeMove,home,batch,-1,true).moved==6&&freeMove.tiles[home].army==9&&freeMove.ap==0);
    assert(!gather(w,other,batch,-1,true).moved&&!gather(w,home,batch,Worker,true).moved&&w.ap==1);
    auto limited=w;limited.tiles[home].army=8;
    std::reverse(batch.begin(),batch.end());
    auto last=gather(limited,home,batch,-1,true);
    assert(last.moved==1&&last.stack.army==9&&last.skipped==6&&last.sources.front()==home+1);
    auto merged=gather(w,home,batch,Infantry,true);
    assert(w.ap==1&&target.army==9&&fieldAttack(w,target)==fieldAttack(w,preview.stack)&&merged.sources==preview.sources);
    assert(readyCount(target)==3&&readyCount(w.tiles[home+3],Worker)==1);
    for(int i:sources)assert(!w.tiles[i].army&&w.tiles[i].owner==0);
    assert(w.tiles[home+3].workers==1&&distantForce.army==1&&!w.civ[0].money);
    auto& adjacentForce=w.tiles[home+1];adjacentForce.owner=-1;adjacentForce.camp=0;adjacentForce.army=3;adjacentForce.specialists[Scout-1]=2;
    target.army=1;target.moved={};target.veteran=0;adjacentForce.veteran=1;w.ap=3;
    assert(moveRange(w,home+1,-1,MarchReserve)==7&&moveRange(w,home+1,-1)==4);
    auto march=reinforcement(w,home+1,home,Infantry,March);
    auto partial=gather(w,home,batch,Infantry,true);
    assert(partial.moved==1&&target.veteran==1&&march.veteran==target.veteran&&troops(adjacentForce,Scout)==2);
    auto rest=gather(w,home,{home+1},-1,true);
    assert(rest.moved==2&&!rest.exposed&&adjacentForce.camp<0&&adjacentForce.owner<0&&troops(target,Scout)==2);
    target.army=9;
    assert(!gather(w,home,{home+6},-1,true).moved&&w.ap==3);
}
void neutralGround(){
    int field=home+2,next=home+3;
    auto w=opening();
    w.tiles[field]={};w.tiles[next]={};
    auto& camp=w.tiles[field];camp.resource=2;camp.seen=17;
    w.civ[0].money=0;
    int area=land(w,0);
    auto y=income(w,0);
    assert(act(w,March,home,field,Scout).empty());
    assert(camp.camp==0&&camp.owner==-1&&land(w,0)==area&&visible(w,0,next));
    assert(income(w,0).money==y.money&&income(w,0).ore==y.ore);
    blocked(w,Settle,field);blocked(w,Improve,field,Road);blocked(w,Muster,field);
    blocked(w,BuyLand,field);blocked(w,InfluenceLand,field);assert(check(w,MoveWorker,home,field).empty());
    auto combined=reinforcement(w,home,field,-1,March);
    assert(fieldAttack(w,combined)>fieldAttack(w,camp));
    order(w,March,home,field);
    assert(camp.army==3&&camp.specialists==combined.specialists&&camp.owner==-1);
    blocked(w,March,field,next);
    advance(w);advance(w);
    order(w,March,field,next);
    assert(!camp.army&&camp.camp==-1&&camp.owner==-1&&w.tiles[next].camp==0);
    w.civ[0].culture=12;order(w,InfluenceLand,next);
    assert(w.tiles[next].owner==0&&w.tiles[next].camp==-1&&w.civ[0].culture==2);
    assert(land(w,0)==area+1);
    auto trial=opening();
    trial.tiles[field]={};trial.tiles[field].seen=17;
    order(trial,BuyLand,field);
    assert(trial.tiles[field].owner==0&&!trial.tiles[field].army&&trial.civ[0].money==103);
    blocked(trial,BuyLand,field);
    trial.tiles[next]={};auto& rival=trial.tiles[next];rival.seen=17;rival.army=2;rival.camp=1;
    blocked(trial,BuyLand,next);blocked(trial,March,home,next);
    trial.links[0][1].peace=1;blocked(trial,Assault,home,next);trial.links[0][1].peace=0;
    battleResult(trial,forecast(trial,home,next),true,100,0);
    assert(rival.owner==0&&rival.camp==-1&&trial.links[0][1].opinion==-22);
    auto full=opening();full.tiles[field]={};auto& g=full.tiles[field];
    g.army=2;g.camp=0;g.seen=17;auto result=reinforcement(full,home,field,-1,March);
    order(full,March,home,field);
    assert(g.army==3&&full.tiles[home].army==2&&g.specialists==result.specialists);
    blocked(full,March,home,field);
}
void cityQueues(){
    auto w=opening();
    trainOfficers(w,0,6);
    auto& town=w.tiles[home];
    auto reject=[&](int city,int project){
        auto error=queueCheck(w,city,project);
        assert(!error.empty()&&enqueue(w,city,project)==error);
    };
    assert(!queueSize(town));
    reject(other,Army);reject(home+1,Army);reject(home,Idle);reject(home,Projects);
    reject(home,Mill);reject(home,Tanks);
    const std::array<int,5> plan={Farm,Workers,Scouts,Scouts,Fort};
    assert(enqueue(w,home,Farm).empty());
    town.governor=true;
    advance(w);advance(w);
    const int work=town.works;
    assert(work>0&&town.project==Farm);
    reject(home,Farm);
    for(int p:{Workers,Scouts,Scouts,Fort})assert(enqueue(w,home,p).empty());
    reject(home,Army);
    blocked(w,Build,home,Rangers);
    assert(queueSize(town)==5&&town.works==work&&w.ap==4);
    for(int k=0;k<5;++k)assert(queuedProject(town,k)==plan[k]);

    // Removing a later batch closes the gap without restarting production.
    auto edit=w;
    auto& line=edit.tiles[home];
    assert(!cancelProject(edit,home,-1).empty()&&!cancelProject(edit,home,5).empty());
    assert(cancelProject(edit,home,2).empty()&&line.works==work&&queueSize(line)==4);
    assert(queuedProject(line,2)==Scouts&&queuedProject(line,3)==Fort&&!line.pending.back());
    assert(!enqueue(edit,home,Fort).empty());
    assert(cancelProject(edit,home,0).empty()&&line.project==Workers&&!line.works&&!line.has(Farm));
    order(edit,Rush,home);
    assert(line.workers==3&&line.project==Scouts&&queueSize(line)==2&&!line.works);

    // Resume mid-project and finish all five jobs through normal hotseat
    // turns. The governor must not replace a player order at any handoff.
    fs::path dir=fs::path("tmp")/("empire-queue-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    assert(fs::create_directories(dir));
    auto slot=(dir/"queue.sav").wstring();
    World game;
    assert(save(w,slot)&&load(game,slot));
    auto& city=game.tiles[home];
    assert(city.works==work&&city.pending==town.pending&&city.governor);
    for(int k=0;k<5;++k){
        int size=5-k;
        assert(queueSize(city)==size&&city.project==plan[k]);
        int unit=trainedKind(plan[k]);
        int expected=unit<0?0:troops(city,unit)+batch(game,0,unit);
        for(int turn=0;turn<30&&queueSize(city)==size;++turn){
            assert(city.project==plan[k]);
            advance(game);advance(game);
        }
        assert(queueSize(city)==size-1);
        if(unit<0)assert(city.has(plan[k]));
        else assert(troops(city,unit)==expected&&city.ready==unit);
    }
    assert(!city.project&&!city.works&&city.workers==3&&troops(city,Scout)==3);
    advance(game);advance(game);
    assert(city.project!=Idle);

    auto full=opening();
    auto& paused=full.tiles[home];
    paused.workers=6;
    assert(!enqueue(full,home,Workers).empty());
    for(int p:{Farm,Workers,Fort})assert(enqueue(full,home,p).empty());
    paused.damage=1;
    advance(full);advance(full);
    assert(!paused.damage&&!paused.works&&paused.project==Farm&&queueSize(paused)==3);
    order(full,Rush,home);
    assert(paused.project==Workers&&queueSize(paused)==2);
    for(int n=0;n<6;++n){advance(full);advance(full);}
    assert(paused.workers==6&&paused.project==Workers&&queueSize(paused)==2&&!paused.has(Fort));
    assert(deploymentReady(full,home)&&deploymentShortfall(full,home)==1);
    blocked(full,Rush,home);
    order(full,MoveWorker,home,home+1);
    assert(deploymentReady(full,home)&&!deploymentShortfall(full,home));
    int recoveredWork=output(full,home).work;
    advance(full);advance(full);
    assert(paused.workers==6&&paused.ready==Worker&&paused.project==Fort&&queueSize(paused)==1);
    assert(paused.works==recoveredWork);

    // A colony ship reserves ore once across all cities and active slots.
    auto space=opening();
    auto& civ=space.civ[0];civ.stage=2;civ.tech=(1<<Rocketry)|(1<<Fusion);civ.ore=80;
    int outpost=home+3;
    auto& port=space.tiles[outpost];port={};port.pop=2;port.owner=0;
    assert(enqueue(space,home,Workers).empty()&&enqueue(space,home,Colony).empty()&&civ.ore==40);
    assert(!enqueue(space,home,Colony).empty()&&!enqueue(space,outpost,Colony).empty());
    blocked(space,Build,outpost,Colony);
    // Even a matching checksum cannot legitimize a malformed queue. A
    // rejected import must preserve both the live order and its ore deposit.
    World intact;
    assert(save(space,slot)&&load(intact,slot)&&intact.civ[0].ore==40&&queuedProject(intact.tiles[home],1)==Colony);
    auto invalid=[&](const World& bad){
        assert(save(bad,slot)&&!load(intact,slot));
        assert(intact.civ[0].ore==40&&queuedProject(intact.tiles[home],1)==Colony);
    };
    auto duplicate=space;
    duplicate.tiles[outpost].project=Workers;
    duplicate.tiles[outpost].pending[0]=Colony;
    invalid(duplicate);
    for(int p:{Idle,Farm,Fort,Tanks,Projects}){
        auto bad=w;
        bad.tiles[home].pending[1]=p;
        invalid(bad);
    }
    assert(cancelProject(space,home,1).empty()&&civ.ore==80);
    assert(!cancelProject(space,home,1).empty()&&civ.ore==80);
    assert(enqueue(space,home,Colony).empty()&&civ.ore==40);
    order(space,Rush,home);
    assert(space.tiles[home].project==Colony&&civ.ore==40);
    assert(cancelProject(space,home,0).empty()&&civ.ore==80);

    auto captured=w;
    auto& cityLost=captured.tiles[home];cityLost.army=0;cityLost.specialists={};cityLost.seen|=34;
    captured.tiles[home+1].owner=1;captured.active=1;
    order(captured,Assault,home+1,home);
    assert(cityLost.owner==1&&!cityLost.works&&!cityLost.project&&!cityLost.governor);
    assert(std::all_of(cityLost.pending.begin(),cityLost.pending.end(),[](int p){return p==Idle;}));
    fs::remove(slot);fs::remove(dir);
}
void researchQueues(){
    auto w=opening();
    auto& c=w.civ[0];w.ap=0;c.studied=11;
    auto reject=[&](int k){
        auto before=c;
        auto error=queueTechCheck(w,k);
        assert(!error.empty()&&enqueueTech(w,k)==error);
        assert(c.research==before.research&&c.researchQueue==before.researchQueue&&c.studied==before.studied);
    };
    assert(validResearch(c)&&researchSize(c)==1&&queuedTech(c,0)==Irrigation);
    assert(queuedTech(c,-1)==-1&&queuedTech(c,1)==-1&&queuedTech(c,5)==-1);
    auto switched=w;
    assert(cancelTech(switched,0).empty()&&switched.civ[0].research!=Irrigation);
    assert(validResearch(switched.civ[0])&&researchSize(switched.civ[0])==1&&switched.civ[0].studied==11);
    reject(-1);reject(TechCount);reject(Irrigation);reject(Steel);
    const std::array<int,5> plan={Irrigation,Tools,Steel,Electricity,Computing};
    for(int i=1;i<5;++i){
        assert(queueTechCheck(w,plan[i]).empty()&&enqueueTech(w,plan[i]).empty());
        assert(validResearch(c)&&researchSize(c)==i+1&&queuedTech(c,i)==plan[i]);
        reject(plan[i]);
    }
    reject(Writing); // Eligible, but all five slots are occupied.
    assert(!cancelTech(w,-1).empty()&&!cancelTech(w,5).empty());
    assert(!cancelTech(w,1).empty()); // Steel depends on Metallurgy.
    blocked(w,Research,Tools); // Redirecting would duplicate slot 2.
    for(int i=0;i<5;++i)assert(queuedTech(c,i)==plan[i]);
    assert(c.studied==11&&!w.ap);

    auto edit=w;
    auto& branch=edit.civ[0];
    assert(cancelTech(edit,0).empty()&&branch.research==Tools&&branch.studied==11);
    assert(researchSize(branch)==4&&branch.researchQueue.back()==-1);
    assert(!cancelTech(edit,0).empty()&&branch.research==Tools);
    blocked(edit,Research,Writing); // Would orphan Steel.
    assert(cancelTech(edit,3).empty()&&enqueueTech(edit,Writing).empty());
    assert(cancelTech(edit,2).empty()&&queuedTech(branch,2)==Writing&&queuedTech(branch,3)==-1);
    assert(validResearch(branch)&&branch.studied==11&&!edit.ap);

    // Complete each active choice on a separate turn. Science over the cost
    // carries into the next choice and automatic research resumes at the end.
    for(int i=0;i<5;++i){
        assert(w.active==0&&c.research==plan[i]&&researchSize(c)==5-i);
        int earned=income(w,0).science;
        c.studied=scienceCost(w,c.research)-1;
        advance(w);
        assert(c.knows(plan[i])&&c.studied==earned-1&&validResearch(c));
        advance(w);
    }
    assert(researchSize(c)==1&&c.research>=0&&!c.knows(c.research));
    reject(Computing);

    // Stellar physics needs both branches. Neither one is enough alone.
    auto late=opening();
    auto& tech=late.civ[0];
    tech.tech=(1<<Tools)|(1<<Steel)|(1<<Engines);
    order(late,Research,Electricity);
    auto rocketOnly=late;
    assert(enqueueTech(rocketOnly,Rocketry).empty()&&!enqueueTech(rocketOnly,Stars).empty());
    assert(enqueueTech(late,Computing).empty()&&enqueueTech(late,Fusion).empty());
    assert(!enqueueTech(late,Stars).empty());
    assert(enqueueTech(late,Rocketry).empty()&&enqueueTech(late,Stars).empty());
    assert(validResearch(tech)&&queuedTech(tech,4)==Stars);
    assert(!cancelTech(late,2).empty()&&!cancelTech(late,3).empty());
    assert(validResearch(tech)&&researchSize(tech)==5);

    // The last undiscovered topic cannot be replaced. Completing it should
    // leave no automatic topic and never shift an invalid bit index.
    auto final=opening();
    auto& last=final.civ[0];last.tech=(1<<Stars)-1;last.research=Stars;
    last.studied=scienceCost(final,Stars)-1;
    assert(!cancelTech(final,0).empty()&&last.research==Stars);
    advance(final);
    assert(last.knows(Stars)&&validResearch(last)&&researchSize(last)==0&&last.research==-1);
}
void roadNetwork(){
    // Bare dunes pay no credits for staffing. Both improvements keep
    // producing when the builder returns to the city.
    for(bool roadFirst:{false,true}){
        auto w=opening();
        auto& plot=w.tiles[home+1];
        plot={};plot.terrain=3;plot.owner=0;plot.seen=17;plot.district=home;
        auto before=income(w,0);
        int cash=w.civ[0].money;
        plot.workers=1;
        assert(output(w,home+1).money==0&&output(w,home+1).ore==0);
        order(w,Improve,home+1,roadFirst?Road:Quarry);
        order(w,Improve,home+1,roadFirst?Quarry:Road);
        assert(w.civ[0].money==cash-16&&plot.builds[0]==2);
        order(w,MoveWorker,home+1,home);
        auto after=income(w,0);
        assert(!plot.workers&&plot.road()&&plot.improvement==Quarry);
        assert(after.money==before.money+2&&after.ore==before.ore+2);
    }
    for(int k:{Crops,Quarry,Sawmill})for(bool roadFirst:{false,true}){
        auto w=opening();
        auto& field=w.tiles[home+1];field.terrain=k==Crops?0:k==Quarry?2:1;
        field.workers=1;
        auto before=income(w,0);
        order(w,Improve,home+1,roadFirst?Road:k);
        order(w,Improve,home+1,roadFirst?k:Road);
        auto after=income(w,0);
        assert(field.improvement==k&&field.road()&&w.civ[0].money==99&&after.money==before.money+2);
        assert(after.food==before.food+2*(k==Crops)&&after.ore==before.ore+2*(k==Quarry)&&after.work==before.work+2*(k==Sawmill));
        for(int j=Crops;j<=Road;++j)blocked(w,Improve,home+1,j);
    }
    auto w=opening();
    for(int i=1;i<=9;++i){
        auto& t=w.tiles[home+i];t={};t.owner=0;t.seen=17;
    }
    w.tiles[home+1].improvement=Crops;
    blocked(w,Pave,home,home+4); // Four new sections exceed a fresh worker's three charges.
    w.tiles[home+4].pop=1;w.tiles[home+8].pop=1;
    blocked(w,March,home,home+5);
    w.civ[0].money=23;blocked(w,Pave,home,home+4);
    w.civ[0].money=60;w.tiles[home+3].disaster=1;blocked(w,Pave,home,home+4);
    assert(!w.tiles[home+1].road());w.tiles[home+3].disaster=0;
    order(w,Pave,home,home+4);
    assert(w.civ[0].money==36&&!buildsLeft(w.tiles[home+4]));
    blocked(w,Pave,home+4,home+8);
    advance(w);advance(w);
    w.civ[0].money=36;
    order(w,Pave,home+4,home+8);
    assert(w.civ[0].money==12&&w.tiles[home+8].workers==1&&w.tiles[home].workers==1);
    assert(w.tiles[home+1].paved&&w.tiles[home+1].improvement==Crops);
    blocked(w,MoveWorker,home+8,home);
    advance(w);advance(w);
    blocked(w,Pave,home+8,home+4);
    Routes r(w,home,4);
    assert(r.cost[home+8]==8&&r.path(home+8).size()==9);
    assert(!r.previous[home+9]&&!roadLink(w,home,home+2));
    blocked(w,March,home,home+9);
    w.tiles[home+3].improvement=NoWork;
    blocked(w,March,home,home+8);
    w.tiles[home+3].improvement=Road;
    order(w,March,home,home+8);
    assert(w.tiles[home+8].army==3&&!w.tiles[home].army);
    order(w,MoveWorker,home+8,home);
    auto trial=opening();
    for(int i=1;i<=3;++i){auto& t=trial.tiles[home+i];t={};t.seen=17;}
    assert(check(trial,MoveWorker,home,home+3).empty());
    for(int j:nearTiles(home+3))if(j!=home+2)trial.tiles[j].terrain=6;
    trial.tiles[home+2].seen=1;blocked(trial,AdvanceLine,home,home+3);
    assert(check(trial,MoveWorker,home,home+3).empty()); // Unobserved neutral corridor.
    trial.tiles[home+2].seen=17;trial.tiles[home+2].owner=1;
    blocked(trial,MoveWorker,home,home+3);
    blocked(trial,AdvanceLine,home,home+3);
    trial.tiles[home+2].owner=-1;
    order(trial,AdvanceLine,home,home+3);
    assert(trial.tiles[home+3].army==3&&trial.tiles[home+2].owner==-1&&trial.civ[0].money==103);
}

void settlers(){
    auto w=opening();
    int site=home+3;
    for(int j:{home+2,site}){w.tiles[j]={};w.tiles[j].seen=17;}
    auto& city=w.tiles[home];auto& camp=w.tiles[site];
    assert(!city.settlers&&training[Settler]==Settlers&&workCost(w,Settlers)==32);
    blocked(w,MoveSettler,home,site);
    order(w,Build,home,Settlers);order(w,Rush,home);
    assert(city.ready==Settler&&city.settlers==1&&readyCount(city,Settler)==1);
    assert(holdPosition(w,home,Settler)&&!readyCount(city,Settler)&&readyCount(city)==3);
    assert(!act(w,Assault,home,other,Settler).empty());
    assert(!act(w,March,home,home+1,Settler).empty());
    order(w,MoveSettler,home,site);
    assert(!city.settlers&&city.workers==2&&city.army==3&&!city.held[Settler]);
    assert(camp.owner<0&&camp.side()==0&&camp.settlers==1&&!deployable(camp,Settler));
    blocked(w,MoveSettler,site,home);
    blocked(w,Settle,site);
    order(w,BuyLand,site);
    assert(camp.owner==0&&camp.district==home);
    w.civ[0].money=0;w.civ[0].ore=0;
    order(w,Settle,site);
    assert(camp.pop==1&&!camp.settlers&&!camp.moved[Settler]&&camp.district==-1&&towns(w,0)==2);
    assert(camp.workers==2&&buildsLeft(camp)==6&&camp.army==3);
    assert(troops(camp,Infantry)==1&&troops(camp,Ranger)==1&&troops(camp,Scout)==1);
    assert(!w.civ[0].money&&!w.civ[0].ore);
    blocked(w,Settle,site);
}
void foundingCrews(){
    // The settlement preview and the actual grants use the founding nation's research.
    for(int side=0;side<Players;++side)for(int third:{Scout,Gun,Tank})for(int terrain:{0,1,2}){
        World w;start(w,51703,0,4,1,false,1);w.active=side;
        auto& nation=w.civ[side];
        if(third!=Scout)nation.tech|=(1<<Tools)|(1<<Steel);
        if(third==Tank)nation.tech|=1<<Engines;
        int site=w.home(side)+(side<2?3:-3);
        auto& t=w.tiles[site];t={};t.owner=side;t.settlers=1;t.terrain=terrain;
        sight(w);
        auto preview=foundingCrew(nation,t);
        order(w,Settle,site);
        assert(t.workers==2&&readyCount(t,Worker)==2&&buildsLeft(t)==6);
        assert(t.army==3&&readyCount(t)==3&&armyLimit(w,side)==3);
        assert(troops(t,Infantry)==1&&troops(t,Ranger)==1&&troops(t,third)==1);
        assert(preview.specialists==t.specialists&&preview.army==t.army&&preview.workers==t.workers);
        blocked(w,Muster,site);
    }
    // One vacancy. Rough terrain favors a ranger over armor.
    const int site=home+3;
    for(int terrain:{0,1,2}){
        auto w=opening();trainOfficers(w);
        auto& t=w.tiles[site];t={};t.owner=0;t.settlers=1;t.terrain=terrain;
        t.army=2;t.specialists[Scout-1]=2;t.fortified=1<<Scout;t.veteran=2;
        order(w,Settle,site);
        assert(t.army==3&&troops(t,Scout)==2&&troops(t,terrain?Ranger:Tank)==1);
        assert(t.veteran==2&&t.fortified==(1<<Scout)&&readyCount(t)==1);
    }
    // An academy raises the cap, but founding must leave a larger party alone.
    auto w=opening();trainOfficers(w);
    auto& t=w.tiles[site];t={};t.owner=0;t.settlers=1;
    t.workers=4;t.builds={3,2,1,0};t.moved[Worker]=1;t.held[Worker]=1;
    t.army=5;t.specialists={1,1,0,0};t.held[Infantry]=2;t.moved[Scout]=1;
    auto before=t;
    order(w,Settle,site);
    assert(t.army==5&&t.specialists==before.specialists&&t.workers==4&&t.builds==before.builds);
    assert(t.moved==before.moved&&t.held==before.held&&readyCount(t)==2&&readyCount(t,Worker)==2);
}
World coastalVillage(int town){
    auto w=opening();
    auto& site=w.tiles[town];site={};site.owner=0;site.settlers=1;site.workers=1;site.army=2;site.seen=17;
    for(int j:nearTiles(town)){w.tiles[j]={};w.tiles[j].terrain=6;}
    w.tiles[town-1].terrain=4; // The village has one land approach to the west.
    for(int i:{town-2,town+2}){w.tiles[i]={};w.tiles[i].terrain=6;}
    auto& foreign=w.tiles[town-Cols];foreign.owner=1;foreign.district=other;
    order(w,Settle,town);
    assert(site.pop==1&&foreign.owner==1&&foreign.district==other);
    for(int j:nearTiles(town))if(j!=town-Cols)
        assert(w.tiles[j].owner==0&&w.tiles[j].district==town);
    assert(w.tiles[town-2].owner<0&&w.tiles[town+2].owner<0);
    return w;
}
void coastalWorks(){
    const int town=home+5,bay=town+1,foreign=town-Cols,shore=town-1,outer=town-2;
    auto w=coastalVillage(town);
    auto& city=w.tiles[town];auto& sea=w.tiles[bay];auto& c=w.civ[0];
    assert(sea.terrain==6&&!c.knows(Sailing));
    blocked(w,Build,town,Harbor);
    city.settlers=1;
    for(Action a:{March,MoveWorker,MoveSettler,Pave})blocked(w,a,town,bay);
    blocked(w,Settle,bay);blocked(w,Muster,bay);
    blocked(w,Assault,town,foreign);blocked(w,BuyLand,foreign);
    assert(!act(w,Improve,town,Fishery,foreign).empty());
    assert(!act(w,Improve,town,Fishery,shore).empty());
    for(int project:{Crops,Quarry,Sawmill,Road})assert(!act(w,Improve,town,project,bay).empty());
    assert(buildsLeft(city)==6&&c.money==115);
    int food=output(w,town).food,capitalFood=output(w,home).food;
    auto automatic=w;
    automatic.tiles[shore].terrain=5;
    automatic.tiles[town].jobs=1;
    automatic.civ[0].money=8;
    assert(toggleWorkers(automatic,town).empty());
    auto actions=workerPlans(automatic);
    assert(actions.size()==1&&actions[0].city==town&&actions[0].from==town&&actions[0].project==Fishery);
    int planned=actions[0].to;
    assert(automatic.tiles[planned].improvement==NoWork&&automatic.tiles[planned].terrain==6);
    advance(automatic);
    assert(automatic.tiles[planned].improvement==Fishery&&automatic.tiles[town].workers==2);

    assert(act(w,Improve,town,Fishery,bay).empty());
    assert(sea.improvement==Fishery&&!sea.workers&&city.workers==2&&readyCount(city,Worker)==2);
    assert(output(w,town).food==food+2&&output(w,home).food==capitalFood);
    assert(!act(w,Improve,town,Fishery,bay).empty());
    assert(buildsLeft(city)==5&&c.money==107&&w.ap==3);

    // The bay is friendly, but title cannot expand through water alone.
    c.culture=12;
    assert(visible(w,0,town+2)&&visible(w,0,outer));
    blocked(w,BuyLand,town+2);blocked(w,InfluenceLand,town+2);
    auto influence=w;
    order(influence,InfluenceLand,outer);
    assert(influence.tiles[outer].district==town&&influence.tiles[outer].owner==0&&influence.civ[0].culture==2);
    order(w,MoveWorker,town,shore);
    assert(!act(w,Improve,shore,Fishery,outer).empty());
    order(w,BuyLand,outer);
    assert(w.tiles[outer].district==town&&w.tiles[outer].owner==0&&c.money==95);
    assert(act(w,Improve,shore,Fishery,outer).empty());
    assert(buildsLeft(w.tiles[shore])==1&&c.money==87&&output(w,town).food==food+4);

    // Two adjacent owned ocean tiles must not count as a land bridge for aid.
    auto& gap=w.tiles[home+2];gap={};gap.terrain=6;gap.owner=0;gap.district=home;
    auto& capitalTile=w.tiles[home];capitalTile.terrain=4;capitalTile.food=10;
    assert(!connected(w,home,town));blocked(w,SendFood,home,town);
    c.tech|=(1<<Irrigation)|(1<<Sailing);
    assert(check(w,Build,town,Harbor).empty());
    city.built|=1<<Harbor;blocked(w,SendFood,home,town);
    capitalTile.built|=1<<Harbor;capitalTile.damage=1;blocked(w,SendFood,home,town);
    capitalTile.damage=0;order(w,SendFood,home,town);
    assert(capitalTile.food==5&&city.food==5);
}
void terrainBenefits(){
    // The same formation receives one flat bonus for either seat. A dune
    // aids the side launching the attack, not the side entering it.
    for(int s:{0,1}){
        auto w=opening();w.humans=1;w.active=s;
        int from=w.home(s)+2,to=from+1;
        auto& a=w.tiles[from];auto& b=w.tiles[to];
        a={};a.camp=s;a.army=2;
        b={};b.owner=1-s;b.army=2;
        auto duel=[&]{return forecast(w,from,to);};
        assert(duel().attack==6&&duel().defense==9);
        const auto fromCamp=duel();
        a.owner=s;a.camp=-1;
        assert(duel().attack==7&&duel().defense==9&&duel().odds>fromCamp.odds);
        b.owner=-1;b.camp=1-s;
        assert(duel().attack==7&&duel().defense==8);
        a.owner=-1;a.camp=s;b.owner=1-s;b.camp=-1;
        b.terrain=3;assert(duel().attack==6);
        a.terrain=3;b.terrain=1;
        assert(fieldAttack(w,a)==8&&duel().attack==8);
        assert(fieldDefense(w,b)==9&&positionDefense(w,b)==11&&duel().defense==11);
        b.terrain=2;
        assert(positionDefense(w,b)==12&&duel().defense==12);
        b.terrain=5;
        assert(duel().defense==10);
        w.active=1-s;assert(fortifyGroup(w,to,-1));w.active=s;
        assert(positionDefense(w,b)==14&&duel().defense==14);
        b.pop=2;b.built=1<<Fort;
        assert(positionDefense(w,b)==20&&duel().defense==20);
        b.army=b.fortified=0;
        b.workers=b.settlers=1;
        assert(!homePride(b)&&!positionDefense(w,b)&&!duel().defense);
    }

    // A worker can remain in camp, but the extra ring of sight goes away
    // when the last soldier leaves, without erasing explored land.
    for(int kind:{Infantry,Scout}){
        auto w=opening();
        int from=home+4,ridge=from+1,edge=ridge+(kind==Scout?4:2);
        auto& a=w.tiles[from];auto& b=w.tiles[ridge];
        a={};a.owner=0;a.army=1;a.workers=1;
        if(kind==Scout)a.specialists[Scout-1]=1;
        b={};b.terrain=2;
        order(w,MoveWorker,from,ridge);
        assert(!ground(b).sight&&!visible(w,0,edge));
        order(w,March,from,ridge);
        assert(b.owner<0&&ground(b).sight==1&&visible(w,0,edge)&&!visible(w,0,edge+1));
        advance(w);advance(w);
        order(w,March,ridge,from);
        assert(b.workers&&!ground(b).sight&&!visible(w,0,edge)&&(w.tiles[edge].seen&1));
    }

    // A worker and two soldiers share one yield. Keep normal improvements
    // after the last unit leaves and allocate food only to the local city.
    const int town=home+5,plot=town-1;
    for(int terrain:{0,4}){
        auto w=coastalVillage(town);
        auto& t=w.tiles[plot];t.terrain=terrain;t.improvement=Crops;t.paved=true;
        int food=output(w,town).food,capitalFood=output(w,home).food,cash=income(w,0).money;
        auto verify=[&](bool active){
            int grain=active&&terrain==0,credit=active&&terrain==4;
            assert(output(w,town).food==food+grain&&output(w,home).food==capitalFood);
            assert(output(w,plot).money==2+credit&&income(w,0).money==cash+credit);
        };
        verify(false);
        order(w,MoveWorker,town,plot);verify(true);
        order(w,March,town,plot);verify(true);
        Tile camp=t;camp.owner=-1;camp.camp=0;
        assert(!ground(camp).food&&!ground(camp).credits);
        t.disaster=1;assert(!ground(t).food&&!ground(t).credits);t.disaster=0;
        advance(w);advance(w);
        order(w,MoveWorker,plot,town);verify(true);
        order(w,March,plot,town);verify(false);
        t.settlers=1;verify(false);
    }
}
void expansion(){
    World w=opening();
    int edge=-1,nearby=-1,site=-1;
    for(int a:nearTiles(home))for(int b:nearTiles(a))for(int c:nearTiles(b))
        if(distance(home,b)==2&&distance(home,c)==3&&w.tiles[b].terrain!=6&&w.tiles[c].terrain!=6)
            {edge=a;nearby=b;site=c;}
    assert(site>=0);
    blocked(w,Claim,home,home);assert(check(w,Claim,edge,nearby).empty());blocked(w,Claim,home,N);
    w.tiles[edge].settlers=1;blocked(w,Settle,edge); // Too close to the capital.
    assert(check(w,March,home,nearby).empty());
    order(w,Rally,edge);
    assert(w.tiles[edge].army==3&&w.tiles[home].army==1);
    assert(readyCount(w.tiles[edge])==1&&readyCount(w.tiles[home])==1);
    order(w,Claim,edge,nearby);
    assert(w.ap==3&&w.civ[0].money==103&&w.tiles[nearby].army==1);
    blocked(w,MarchReserve,edge,nearby);
    blocked(w,Claim,nearby,site);
    advance(w);advance(w);
    order(w,MarchReserve,edge,nearby);
    int credits=w.civ[0].money;
    order(w,Claim,nearby,site);
    assert(w.ap==3&&w.tiles[site].owner==0&&w.tiles[nearby].army==1&&w.civ[0].money==credits-12);
    blocked(w,Settle,site); // A soldier alone cannot found a city.
    order(w,MoveSettler,edge,site);
    w.ap=0;
    blocked(w,Settle,site);
    // Research and city production are available between orders.
    order(w,Research,Tools);order(w,Build,home,Farm);
    advance(w);
    assert(w.active==1&&w.round==2&&w.tiles[home].works>0);
    blocked(w,Build,home,Fort);
    advance(w);
    assert(w.active==0&&w.round==3&&w.ap==4);
    int funds=w.civ[0].money,ore=w.civ[0].ore;
    order(w,Settle,site);
    assert(towns(w,0)==2&&w.tiles[site].pop==1&&w.tiles[site].name!=w.tiles[home].name);
    assert(w.civ[0].money==funds&&w.civ[0].ore==ore&&!w.tiles[site].settlers);
    // The old field recruitment order cannot add troops to occupied or
    // empty land. Soldiers already here can still fortify in place.
    assert(w.civ[0].money>=24&&w.civ[0].ore>=3);
    blocked(w,Muster,nearby);
    assert(fortifyGroup(w,nearby,-1)&&w.tiles[nearby].army==1);
    order(w,March,nearby,edge);
    blocked(w,Muster,nearby);
    assert(w.tiles[site].army==3&&w.tiles[site].workers==2);
    blocked(w,Muster,site);
    order(w,MarchReserve,site,nearby);
    assert(w.tiles[site].army==1&&w.tiles[nearby].army==2);
    order(w,Muster,site);
    assert(w.tiles[nearby].army==2&&w.tiles[site].army==1+recruit(w,0));
}

void cities(){
    World w=opening();
    auto& c=w.civ[0];auto& t=w.tiles[home];
    blocked(w,Build,home,Mill);blocked(w,Research,Steel);
    blocked(w,Survey,home);blocked(w,Government,2);blocked(w,Belief,1);
    order(w,Build,home,Farm);
    int priceNow=price(w,t);
    order(w,Rush,home);
    assert(t.has(Farm)&&capacity(t)==7&&c.money==115-priceNow&&!t.works&&!t.project);
    blocked(w,Build,home,Farm);
    order(w,Research,Tools);
    c.studied=techs[Tools].cost-1;
    t.food=growth(t)-1;
    advance(w);advance(w);
    assert(c.knows(Tools)&&c.research!=Tools&&c.era==1&&t.pop==4);
    order(w,Research,Steel);order(w,Build,home,Mill);
    int work=output(w,home).work;
    for(int turn=0;turn<16&&!t.has(Mill);++turn){advance(w);advance(w);}
    assert(t.has(Mill)&&t.project==Idle);
    t.disaster=0;
    assert(output(w,home).work>=work+4);
    int full=output(w,home).work;
    t.damage=3;
    blocked(w,Build,home,Fort);
    assert(output(w,home).work==full-4);
    order(w,Repair,home);assert(output(w,home).work==full);
    t.loyalty=60;order(w,Festival,home);assert(t.loyalty==85);
    c.tech|=(1<<Writing)|(1<<Philosophy);
    order(w,Government,2);order(w,Belief,1);
    assert(c.govt==2&&c.faith==1);
    advance(w);advance(w);
    order(w,Taxes,2);assert(c.tax==2);
    int remote=-1;
    for(int i=0;i<N;++i)if(distance(home,i)==5&&!visible(w,0,i)){remote=i;break;}
    assert(remote>=0);
    order(w,Survey,remote);assert(visible(w,0,remote));
    advance(w);advance(w);
    assert(!visible(w,0,remote)&&(w.tiles[remote].seen&1));

    // A remote garrison needs land access or a port at each end.
    auto& outpost=w.tiles[starts[2]];
    outpost.owner=0;outpost.pop=3;outpost.army=3;
    c.officers=true;
    c.tech|=1<<Sailing;
    blocked(w,March,home,starts[2]);
    t.built|=1<<Harbor;outpost.built|=1<<Harbor;
    order(w,March,home,starts[2]);
    assert(!t.army&&outpost.army==6);
}

void armyProgression(){
    // Identical openings for allies, opponents and computer seats.
    World teams;start(teams,51703,0,4,1,true,1);
    for(int s=0;s<teams.players;++s){
        auto& capitalTile=teams.tiles[teams.home(s)];
        assert(!teams.civ[s].officers&&armyLimit(teams,s)==3&&capitalTile.army==3);
        assert(troops(capitalTile,Infantry)==1&&troops(capitalTile,Scout)==1&&troops(capitalTile,Ranger)==1);
        assert(capitalTile.workers==2&&buildsLeft(capitalTile)==6&&recruit(teams,s)==2);
        for(int k=0;k<Worker;++k)assert(batch(teams,s,k)==(k==Infantry?2:1));
        for(int i:nearTiles(teams.home(s)))assert(teams.tiles[i].owner==s&&teams.tiles[i].army==1);
    }
    constexpr int attacks[]={3,3,4,8,4,3,5,2,1,4,2,5,3,2,4,1,4,3,1,9};
    constexpr int defenses[]={4,2,3,6,2,4,3,5,1,4,3,4,3,3,3,2,3,2,3,6};
    static_assert(std::size(attacks)==Worker&&std::size(defenses)==Worker);
    for(int k=Infantry;k<Worker;++k){
        Tile t;t.owner=0;t.army=1;
        if(k!=Infantry)t.specialists[k-1]=1;
        assert(unitAttack[k]==attacks[k]&&unitDefense[k]==defenses[k]);
        assert(fieldAttack(teams,t)==attacks[k]+1&&fieldDefense(teams,t)==defenses[k]+1);
        t.owner=-1;t.camp=0;
        assert(fieldAttack(teams,t)==attacks[k]&&fieldDefense(teams,t)==defenses[k]);
    }

    auto w=opening();
    auto& city=w.tiles[home];auto& c=w.civ[0];
    int second=home+4;
    auto& outpost=w.tiles[second];outpost={};outpost.owner=0;outpost.pop=2;
    blocked(w,Build,home,WarCollege);assert(!enqueue(w,home,WarCollege).empty());
    assert(projects[WarCollege].need==Writing&&workCost(w,WarCollege)==48);
    c.tech|=1<<Writing;c.money=600;
    blocked(w,Build,home,WarCollege);
    city.built|=buildingBit(Barracks)|buildingBit(Garrison);
    assert(enqueue(w,home,WarCollege).empty());
    assert(!enqueue(w,second,WarCollege).empty()&&!enqueue(w,home,WarCollege).empty());
    assert(!c.officers&&armyLimit(w,0)==3);
    order(w,Assist,home,home);assert(city.works==3);
    order(w,Rush,home);
    assert(city.has(WarCollege)&&c.officers&&armyLimit(w,0)==6);
    blocked(w,Build,second,WarCollege);
    assert(armyLimit(w,1)==3&&recruit(w,0)==2);
    c.tech|=(1<<Tools)|(1<<Steel);
    assert(armyLimit(w,0)==9&&recruit(w,0)==3&&batch(w,0,Infantry)==3);
    c.tech|=1<<Engines;
    assert(armyLimit(w,0)==12);
    w.civ[1].tech=c.tech;
    assert(armyLimit(w,1)==3);
    for(int k=Scout;k<Worker;++k)assert(batch(w,0,k)==1);

    // Exactly twelve troops under a fully trained command get one extra
    // point after technology modifiers. A detachment loses the bonus.
    city.army=12;city.specialists={};
    assert(hasGeneral(w,city)&&fieldAttack(w,city)==52&&fieldDefense(w,city)==60);
    auto& enemy=w.tiles[home+1];enemy.owner=1;enemy.terrain=0;
    assert(forecast(w,home,home+1).attack==52);
    assert(forecast(w,home,home+1,-1,true).attack==47);
    city.army=11;
    assert(!hasGeneral(w,city)&&fieldAttack(w,city)==47&&fieldDefense(w,city)==54);
    city.army=0;city.seen|=34;w.active=1;
    order(w,Assault,home+1,home);
    assert(city.owner==1&&!city.has(WarCollege)&&!w.civ[1].officers&&armyLimit(w,1)==3);
    assert(c.officers&&armyLimit(w,0)==12&&towns(w,0)==1);
}
void armyCapacity(){
    const int field=home+1;
    auto w=opening();auto& city=w.tiles[home];auto& post=w.tiles[field];
    // Training can be ordered in advance. A two-person batch never appears
    // partially and cannot lose its place in the queue when there is no room.
    assert(enqueue(w,home,Army).empty()&&enqueue(w,home,Farm).empty());
    city.works=workCost(w,Army)-1;
    assert(!deploymentReady(w,home)&&deploymentShortfall(w,home)==2);
    advance(w);advance(w);
    assert(queueSize(city)==2&&city.army==3&&city.works==workCost(w,Army));
    order(w,MarchOne,home,field);
    assert(deploymentReady(w,home)&&deploymentShortfall(w,home)==1);
    blocked(w,Muster,home);blocked(w,Muster,field);blocked(w,Rush,home);
    advance(w);advance(w);
    assert(queueSize(city)==2&&city.army==2&&city.project==Army&&price(w,city)==0);
    order(w,MarchOne,home,field);
    assert(deploymentReady(w,home)&&!deploymentShortfall(w,home));
    auto damaged=w;
    damaged.tiles[home].damage=1;
    advance(damaged);advance(damaged);
    assert(deploymentReady(damaged,home)&&damaged.tiles[home].army==1&&queueSize(damaged.tiles[home])==2);
    // Making room releases the paid batch without a rush. The next item
    // receives that turn's work, even with no civic orders or credits left.
    int work=output(w,home).work;
    w.ap=0;w.civ[0].money=0;
    advance(w);advance(w);
    assert(city.army==3&&post.army==3&&city.ready==Infantry&&readyCount(city)==3);
    assert(city.project==Farm&&queueSize(city)==1&&city.works==work);
    assert(!deploymentReady(w,home)&&!deploymentShortfall(w,home));
    blocked(w,Muster,field);blocked(w,Muster,home);blocked(w,Rally,home);

    // Partial moves on a full front leave the remainder in place and ready.
    auto march=opening();
    auto& reserve=march.tiles[home];auto& line=march.tiles[field];
    line.army=2;
    auto preview=reinforcement(march,home,field,-1,March);
    assert(preview.army==3&&line.army==2&&reserve.army==3);
    order(march,March,home,field);
    assert(line.army==3&&readyCount(line)==2&&reserve.army==2&&readyCount(reserve)==2);
    assert(line.specialists==preview.specialists);
    blocked(march,March,home,field);
    auto rally=opening();
    rally.tiles[field].army=2;
    order(rally,Rally,field);
    assert(rally.tiles[field].army==3&&rally.tiles[home].army==2&&readyCount(rally.tiles[home])==2);
    auto group=opening();
    const std::vector<int> candidates={home,home,home-1};
    auto expected=gather(group,field,candidates,-1,false);
    assert(expected.moved==2&&expected.stack.army==3&&expected.skipped==1);
    auto result=gather(group,field,candidates,-1,true);
    assert(result.moved==2&&result.sources==expected.sources&&group.tiles[field].army==3);
    assert(group.tiles[home].army==1&&readyCount(group.tiles[home])==1&&group.tiles[home-1].army==1);

    // Imported troops over today's limit count as reserves on both sides.
    auto legacy=opening();
    auto& a=legacy.tiles[home];auto& b=legacy.tiles[field];
    a.army=10;a.specialists={};b.owner=1;b.army=12;b.terrain=0;
    assert(!hasGeneral(legacy,b)&&fieldAttack(legacy,a)==10&&fieldDefense(legacy,b)==13);
    auto f=forecast(legacy,home,field);
    assert(f.attack==10&&f.defense==13);
    auto defeat=legacy;
    battleResult(defeat,f,false,0,0);
    assert(defeat.tiles[home].army==7&&readyCount(defeat.tiles[home])==7);
    assert(defeat.tiles[field].owner==1&&defeat.tiles[field].army==12);
    battleResult(legacy,f,true,100,100);
    assert(a.army==7&&readyCount(a)==7&&b.army==3&&b.owner==0&&!readyCount(b));
}
#include "globe_test.inl"
void fieldArmies(){
    globeTests();
    for(int size=1;size<MapSizes;++size)for(int climate=0;climate<3;++climate)for(int seed=1;seed<=80;++seed){
        World w;start(w,seed,climate,4,1,false,1,size);
        assert(w.cols==widths[size]&&w.rows==heights[size]);
        std::vector<int> visit{w.home(0)};bool seen[N]{};seen[visit[0]]=true;
        for(size_t n=0;n<visit.size();++n)for(int i:w.nearTiles(visit[n]))
            if(!seen[i]&&w.tiles[i].terrain!=6){visit.push_back(i);seen[i]=true;}
        for(int i=0;i<N;++i){
            auto& t=w.tiles[i];assert(seen[i]==(t.terrain!=6));
            if(!w.inside(i))assert(t.terrain==6&&!t.seen&&t.owner<0&&!visible(w,0,i));
        }
        for(int side=0;side<4;++side){
            int h=w.home(side);auto& t=w.tiles[h];
            assert(seen[h]&&land(w,side)==7&&capital(w,side)==h&&t.workers==2);
            assert(t.army==3&&troops(t,Infantry)==1&&troops(t,Scout)==1&&troops(t,Ranger)==1);
            bool iron=false,grain=false,coast=false;
            for(int j:w.nearTiles(h)){
                iron|=w.tiles[j].resource==2;grain|=w.tiles[j].resource==1;coast|=w.tiles[j].terrain==4;
            }
            assert(iron&&grain&&coast);
        }
        if(w.wraps()){
            std::vector<int> ocean{0};
            assert(!seen[0]);seen[0]=true;
            for(size_t k=0;k<ocean.size();++k)for(int next:w.nearTiles(ocean[k])){
                if(!seen[next]){seen[next]=true;ocean.push_back(next);}
            }
            assert(ocean.size()+visit.size()==size_t(w.cols*w.rows));
            bool bridge=false;
            for(int y=0;y<w.rows;++y)
                bridge|=w.tiles[w.index(-1,y)].terrain!=6&&w.tiles[w.index(0,y)].terrain!=6;
            assert(bridge);
            for(int x=0;x<w.cols;++x)assert(w.tiles[x].terrain==6&&w.tiles[w.index(x,w.rows-1)].terrain==6);
            for(int side=0;side<Players;++side)assert(w.tiles[w.home(side)+(side<2?-2:2)].terrain==6);
        }
        if(seed==1){
            World race=w;
            race.civ[0].tech|=1<<Fusion;race.civ[0].stage=2;race.civ[0].ore=45;
            race.civ[0].money=2000;
            order(race,Build,race.home(0),Colony);auto& town=race.tiles[race.home(0)];
            assert(price(race,town)==3*workCost(race,Colony));
            town.works=360;advance(race);assert(race.winner==-1&&town.project==Colony);
        }
        w.civ[0].money=2100;w.civ[0].culture=1300;
        assert(goal(w,0,Wealth)<100&&goal(w,0,Culture)<100);
        assert(workCost(w,Colony)>projects[Colony].cost&&scienceCost(w,Stars)>techs[Stars].cost);
    }
    World w=opening();int field=home+1;
    blocked(w,Build,home,Tanks);blocked(w,Build,home,Guns);
    blocked(w,Improve,home,Crops);blocked(w,Improve,field,Quarry);
    blocked(w,MoveWorker,home,other);
    for(int work=Crops;work<=Road;++work){
        auto sample=w;auto& g=sample.tiles[field];
        g.terrain=work==Sawmill?1:work==Quarry?2:0;g.resource=0;
        auto previous=income(sample,0);int range=moveRange(sample,field,-1);
        order(sample,MoveWorker,home,field);
        assert(g.workers==1&&g.army==1&&sample.tiles[home].workers==1);
        order(sample,Improve,field,work);blocked(sample,Improve,field,work);
        blocked(sample,MoveWorker,field,home);
        assert(g.improvement==work&&sample.civ[0].money==107);
        auto now=income(sample,0);
        if(work==Crops)assert(now.food==previous.food+2);
        if(work==Sawmill)assert(now.work==previous.work+2);
        if(work==Road)assert(now.money==previous.money+2&&moveRange(sample,field,-1)==range&&roadLink(sample,field,home));
        if(work==Quarry)assert(now.ore==previous.ore+2);
        advance(sample);advance(sample);
        order(sample,MoveWorker,field,home);
        assert(!g.workers&&g.improvement==work);
    }
    trainOfficers(w);
    for(int k=0;k<Units;++k){
        World game=w;auto& a=game.tiles[home];int before=troops(a,k),n=batch(game,0,k);
        if(k>=Spear&&k<Worker){
            game.civ[0].tech=(1<<TechCount)-1;game.civ[0].research=-1;game.civ[0].money=2000;
            for(auto& line:buildingLines)for(int building:line)a.built|=buildingBit(building);
        }
        order(game,Build,home,training[k]);assert(troops(a,k)==before);
        for(int round=0;round<20&&a.project;++round){advance(game);advance(game);}
        assert(!a.project&&troops(a,k)==before+n&&game.civ[0].stage==0);
        order(game,Build,home,training[k]);order(game,Rush,home);
        assert(troops(a,k)==before+2*n);
        if(k==Worker||k==Settler)continue;
        int qty=troops(a,k),army=a.army;
        assert(act(game,March,home,field,k).empty()&&a.army==army-qty);
        assert(troops(game.tiles[field],k)==qty+(k==Infantry));
        assert(game.tiles[home].workers==2);
        assert(readyCount(game.tiles[field])==1);
        advance(game);advance(game);
        order(game,Rally,home);
        assert(troops(a,k)==qty&&a.army==army);
    }
    World crowded=opening();auto& full=crowded.tiles[home];
    full.workers=6;blocked(crowded,Build,home,Workers);
    full.settlers=6;blocked(crowded,Build,home,Settlers);
    blocked(crowded,Build,home,Army);blocked(crowded,Muster,home);
    assert(enqueue(crowded,home,Scouts).empty());full.works=projects[Scouts].cost-1;
    blocked(crowded,Rush,home);
    advance(crowded);advance(crowded);assert(full.project==Scouts&&price(crowded,full)==0);
    crowded.tiles[field].army=0;
    order(crowded,March,home,field);order(crowded,Rush,home);
    assert(full.army==1&&troops(full,Scout)==1&&full.ready==Scout);
    World explore=opening();
    assert(moveRange(explore,home,Scout)==7&&moveRange(explore,home,Infantry)==4);
    assert(act(explore,March,home,field,Scout).empty());
    int frontier=-1;
    for(int j:nearTiles(field))if(explore.tiles[j].owner<0&&explore.tiles[j].terrain!=6)frontier=j;
    assert(frontier>=0&&!act(explore,AdvanceLine,field,frontier,Scout).empty());
    advance(explore);advance(explore);
    assert(frontier>=0&&act(explore,AdvanceLine,field,frontier,Scout).empty());
    assert(troops(explore.tiles[frontier],Scout)==1&&explore.tiles[field].army==1);
    for(int j=0;j<N;++j)if(explore.inside(j)&&distance(j,frontier)<=3)assert(visible(explore,0,j));
    World game=opening();auto& a=game.tiles[home];auto& b=game.tiles[field];
    trainOfficers(game,1,6);
    b.owner=1;b.terrain=0;b.army=6;b.workers=1;
    assert(!act(game,Assault,home,field,Worker).empty());
    auto attack=forecast(game,home,field,Scout);
    battleResult(game,attack,true,50,100);
    assert(b.owner==0&&b.army==1&&troops(b,Scout)==1&&b.workers==1);
    assert(!deployable(b)&&!deployable(b,Worker)&&readyCount(a)==2);
    assert(a.army==2&&troops(a,Scout)==0&&troops(a,Ranger)==1&&a.workers==2);
    game=opening();
    trainOfficers(game,0,9);trainOfficers(game,1,6);
    auto strength=[&](int attackKind,int defendKind,int terrain=0,bool city=false){
        auto& left=game.tiles[home];auto& right=game.tiles[field];
        left.army=7;left.specialists={};right.army=6;right.owner=1;right.specialists={};
        if(attackKind)left.specialists[attackKind-1]=6;
        if(defendKind)right.specialists[defendKind-1]=6;
        right.terrain=terrain;right.pop=city?3:0;
        return forecast(game,home,field).attack;
    };
    assert(strength(Scout,Ranger)>strength(Scout,Infantry));
    assert(strength(Ranger,Infantry)>strength(Ranger,Scout));
    assert(strength(Ranger,Infantry,1)>strength(Ranger,Infantry));
    assert(strength(Tank,Infantry)>strength(Tank,Infantry,2));
    assert(strength(Gun,Tank)>strength(Gun,Infantry));
    assert(strength(Gun,Infantry,0,true)>strength(Gun,Infantry));
    assert(strength(Gun,Infantry,0,true)>strength(Tank,Infantry));
    auto& left=game.tiles[home];auto& right=game.tiles[field];
    trainOfficers(game);trainOfficers(game,1);
    left.army=11;left.specialists={2,2,2,2};right.army=10;right.specialists={2,2,2,2};
    battleResult(game,forecast(game,home,field,-1,true),false,50,50);
    for(int k=Scout;k<Worker;++k)assert(troops(left,k)==(k<=Gun)&&troops(right,k)==(k<=Gun));
    assert(left.army==6&&right.army==5&&readyCount(left)==1&&readyCount(left,Infantry)==1);
    Tile one=left;one.army=1;one.specialists={};
    assert(forecast(game,home,field).attack==fieldAttack(game,one));
}

void relations(){
    World w=opening();
    auto& p=w.links[0][1];auto& q=w.links[1][0];
    assert(!visible(w,0,other));
    blocked(w,Peace,1);blocked(w,Spy,1);
    order(w,Trade,1);
    assert(p.offer==1&&!q.offer&&!p.trade&&!q.trade);
    blocked(w,Trade,1);
    advance(w);
    int baseline=income(w,1).money;
    order(w,Trade,0);
    assert(!p.offer&&!q.offer&&q.trade==10&&p.trade==10&&income(w,1).money>baseline);
    w.civ[1].tech|=1<<Philosophy;
    order(w,Peace,0);assert(q.offer==2&&!q.peace);
    advance(w);order(w,Peace,1);
    assert(w.links[1][0].brokered&&!w.links[0][1].brokered);
    assert(p.peace==8&&q.peace==8&&!q.offer);
    blocked(w,Sanction,1);
    int cash=w.civ[1].money;
    order(w,Aid,1);assert(w.civ[1].money==cash+35&&w.civ[0].favor>=2);
    w.civ[0].tech|=1<<Computing;
    order(w,Spy,1);assert(visible(w,0,other)&&p.intel==4&&!q.intel);
    blocked(w,Sabotage,1);
    for(int j=0;j<8;++j){advance(w);advance(w);}
    assert(!p.peace&&!q.peace&&!p.intel&&!visible(w,0,other));
    order(w,Spy,1);order(w,Sabotage,1);
    assert(w.tiles[other].damage==3);
    order(w,Sanction,1);
    assert(p.embargo==6&&q.embargo==6&&!p.trade&&!q.trade);
    blocked(w,Trade,1);
}

// Move a border to the capital so a single action exercises the same
// simulation return path as a manually commanded Theater battle.
void front(World& w,int defender=1){
    trainOfficers(w);trainOfficers(w,defender,9);
    auto& t=w.tiles[home+1];
    t.owner=defender;t.district=-1;t.pop=3;t.army=8;t.loyalty=75;t.name=5;t.terrain=0;
    w.tiles[home].army=11;
    w.tiles[home].specialists={}; // exercise the infantry reference odds
}
void veteranRewards(){
    const int field=home+1;
    auto w=opening();front(w);
    auto& column=w.tiles[home];auto& enemy=w.tiles[field];
    assert(!promote(w,home,1).empty()&&!promote(w,-1,1).empty()&&!promote(w,N,1).empty());
    enemy.veteran=1;assert(!promote(w,field,1).empty());
    auto exposed=w;
    exposed.tiles[field].army=0;exposed.tiles[field].veteran=0;
    order(exposed,Assault,home,field);
    assert(!exposed.tiles[field].veteran&&!promote(exposed,field,1).empty());

    // Victory earns one choice even after the column has spent its move.
    battleResult(w,forecast(w,home,field),true,100,100);
    assert(!column.army&&enemy.owner==0&&enemy.veteran==1&&!enemy.traits);
    w.ap=0;
    for(int invalid:{-1,0,3,5,6,7,8})assert(!promote(w,field,invalid).empty());
    assert(promote(w,field,1).empty()&&enemy.traits==1&&!readyCount(enemy)&&!w.ap);
    assert(!promote(w,field,2).empty()&&enemy.traits==1);
    advance(w);advance(w);
    assert(enemy.traits==1&&readyCount(enemy)==enemy.army);

    // Compare bonuses at equal rank, without counting the rank itself twice.
    auto duel=opening();front(duel);
    auto& attacker=duel.tiles[home];auto& defender=duel.tiles[field];
    attacker.veteran=2;defender.veteran=1;duel.ap=0;
    auto initial=forecast(duel,home,field);
    int basePower=fieldAttack(duel,attacker);
    assert(promote(duel,home,1).empty());
    assert(!promote(duel,home,1).empty()&&attacker.traits==1);
    auto boosted=forecast(duel,home,field);
    assert(boosted.attack>initial.attack&&boosted.defense==initial.defense&&fieldAttack(duel,attacker)>basePower);
    assert(!duel.ap&&readyCount(attacker)==11);
    duel.active=1;
    assert(promote(duel,field,2).empty());
    duel.active=0;
    auto guarded=forecast(duel,home,field);
    assert(guarded.defense>boosted.defense&&guarded.attack==boosted.attack);
    assert(promote(duel,home,4).empty()&&attacker.traits==5);
    assert(!promote(duel,home,2).empty());
    // 11 attackers at 50% retain five, then recover two of six casualties.
    battleResult(duel,guarded,true,50,100);
    assert(!attacker.army&&!attacker.veteran&&!attacker.traits);
    assert(defender.army==7&&!readyCount(defender)&&defender.veteran==3&&defender.traits==5);
    assert(promote(duel,field,2).empty()&&defender.traits==7);

    auto retreat=opening();front(retreat);
    auto& a=retreat.tiles[home];auto& b=retreat.tiles[field];
    a.veteran=1;b.veteran=3;a.traits=b.traits=4;
    auto wipe=retreat;
    battleResult(wipe,forecast(wipe,home,field),false,0,0);
    assert(!wipe.tiles[home].army&&!wipe.tiles[home].traits&&!wipe.tiles[home].veteran);
    // Attackers lose seven, defenders lose five. Each side saves two.
    battleResult(retreat,forecast(retreat,home,field),false,40,60);
    assert(a.army==6&&a.traits==4&&!readyCount(a));
    assert(b.army==5&&b.veteran==4&&b.traits==4);

    // Splitting preserves training on both sides of the split.
    auto split=opening();
    auto& source=split.tiles[home];auto& dest=split.tiles[field];
    source.veteran=2;source.traits=5;dest.army=0;
    order(split,MarchOne,home,field);
    assert(source.army==2&&dest.army==1&&source.traits==5&&dest.traits==5);
    assert(source.veteran==2&&dest.veteran==2);
    for(int sent:{4,5,6}){
        auto merge=opening();trainOfficers(merge);
        auto& from=merge.tiles[home];auto& to=merge.tiles[field];
        from.specialists={};from.army=sent;to.army=10-sent;
        from.veteran=to.veteran=1;from.traits=1;to.traits=2;
        auto preview=reinforcement(merge,home,field,-1,March);
        order(merge,March,home,field);
        assert(!from.traits&&!from.veteran&&to.traits==(sent>5?1:2)&&to.traits==preview.traits);
    }
    auto diluted=opening();trainOfficers(diluted);
    auto& veterans=diluted.tiles[home];auto& fresh=diluted.tiles[field];
    veterans.army=6;veterans.veteran=3;veterans.traits=7;fresh.army=4;
    order(diluted,March,home,field);
    assert(fresh.veteran==2&&(fresh.traits==3||fresh.traits==5||fresh.traits==6));

    // Gathering rounds rank once across all arrivals. Even if each individual
    // reinforcement would round up, the final formation has no earned rank.
    auto assembled=opening();trainOfficers(assembled,0,9);
    auto& garrison=assembled.tiles[home];
    garrison.army=2;garrison.specialists={};garrison.veteran=1;garrison.traits=2;
    auto neighbors=nearTiles(home);
    auto preview=gather(assembled,home,neighbors,-1,false);
    assert(preview.moved==6&&!preview.stack.veteran&&!preview.stack.traits);
    assert(garrison.traits==2&&gather(assembled,home,neighbors,-1,true).moved==6);
    assert(!garrison.veteran&&!garrison.traits);
}
void wartimeDiplomacy(){
    auto w=opening();front(w);
    auto& p=w.links[0][1];auto& q=w.links[1][0];
    auto& outpost=w.tiles[home+1];outpost.pop=0;outpost.army=0;
    order(w,Trade,1);
    assert(p.offer==1&&!p.war&&!q.war);
    assert(forecast(w,home,home+1).odds==100&&!p.war&&!q.war);
    order(w,Assault,home,home+1); // Unopposed occupation is still an attack.
    assert(outpost.owner==0&&p.war&&q.war&&!p.offer&&!q.offer);
    const int startRound=w.round;
    assert(p.warStart==startRound&&q.warStart==startRound&&p.opinion==-22);
    blocked(w,Trade,1);
    auto solo=w;
    const int standing=p.opinion;
    order(w,Aid,1);
    assert(p.opinion>standing&&p.opinion==q.opinion&&p.war&&q.war);
    for(int r=0;r<3;++r){
        blocked(w,Peace,1);
        advance(w);blocked(w,Peace,0);advance(w);
    }
    assert(p.war&&q.war&&!p.peace&&!q.peace);
    assert(w.round==startRound+3&&!w.civ[0].knows(Philosophy));
    order(w,Peace,1);
    assert(p.offer==2&&!q.offer&&p.war&&q.war&&!p.peace&&!q.peace);
    blocked(w,Trade,1);
    advance(w);
    blocked(w,Trade,0);
    order(w,Peace,0);
    assert(!p.war&&!q.war&&p.peace==8&&q.peace==8&&!p.offer&&!q.offer);
    assert(!p.warStart&&!q.warStart);
    order(w,Trade,0);advance(w);order(w,Trade,1);
    assert(p.trade&&q.trade&&!p.war&&!q.war);

    // A computer accepts after three rounds if sufficiently friendly, or
    // six rounds regardless of opinion. An embargo cannot prevent a truce.
    solo.humans=1;solo.ap=4;
    auto exhausted=solo;
    order(solo,Aid,1);
    assert(solo.links[0][1].opinion==-10&&solo.links[1][0].war);
    solo.round+=2;
    blocked(solo,Peace,1);
    ++solo.round;
    blocked(solo,Trade,1);
    order(solo,Peace,1);
    assert(!solo.links[0][1].war&&!solo.links[1][0].war&&solo.links[0][1].peace==8);
    exhausted.round+=3;
    order(exhausted,Sanction,1);
    auto& embargo=exhausted.links[0][1];
    assert(embargo.embargo==6&&embargo.opinion==-34&&embargo.warStart==startRound);
    auto offered=exhausted;
    offered.active=1;order(offered,Peace,0);
    assert(offered.links[1][0].offer==2);
    offered.active=0;order(offered,Peace,1);
    assert(!offered.links[0][1].war&&offered.links[1][0].peace==8);
    for(int r=3;r<6;++r){blocked(exhausted,Peace,1);++exhausted.round;}
    order(exhausted,Peace,1);
    assert(!embargo.war&&!embargo.warStart&&embargo.peace==8);
    blocked(exhausted,Trade,1);

    for(bool computer:{true,false}){
        auto offended=opening();offended.humans=computer?1:2;
        auto& link=offended.links[0][1];auto& reverse=offended.links[1][0];
        offended.civ[0].tech|=1<<Computing;
        order(offended,Sanction,1);
        assert(link.opinion==-12&&!link.war);
        order(offended,Spy,1);
        assert(link.opinion==-12&&!link.war);
        order(offended,Sabotage,1);
        assert(link.opinion==-32&&reverse.opinion==-32&&link.war==computer&&reverse.war==computer);
        assert(link.warStart==(computer?offended.round:0));
    }
    auto border=opening();border.humans=1;
    auto& rival=border.tiles[home+1];
    trainOfficers(border,1);rival.owner=1;rival.army=12;rival.specialists={4,4,4,0};
    border.civ[0].culture=20;border.tiles[home].built|=1<<Temple;
    auto& link=border.links[0][1];link.opinion=border.links[1][0].opinion=-18;
    link.peace=border.links[1][0].peace=1;
    blocked(border,Convert,home,home+1);blocked(border,Sanction,1);
    assert(!link.war&&link.opinion==-18);
    link.peace=border.links[1][0].peace=0;
    order(border,Convert,home,home+1);assert(!link.war&&link.opinion==-24&&rival.army==12);
    order(border,Convert,home,home+1);
    assert(link.war&&link.opinion==-30&&link.warStart==border.round);
    assert(rival.owner==0&&rival.army==3&&troops(rival,Infantry)==0&&!hasGeneral(border,rival));

    // Bombardment has its own combat path. A blocked shot changes nothing.
    auto guns=opening(3);front(guns);
    auto& a=guns.links[0][1];auto& b=guns.links[1][0];
    guns.tiles[home].specialists[Gun-1]=2;
    a.trade=b.trade=5;a.peace=b.peace=1;
    assert(!act(guns,Special,home,home+1,Gun).empty()&&!a.war&&!b.war&&a.trade==5);
    a.peace=b.peace=0;
    assert(!act(guns,Special,home,home+1,Gun).empty());
    order(guns,DeclareWar,1);
    assert(act(guns,Special,home,home+1,Gun).empty());
    assert(guns.tiles[home+1].army==6&&a.war&&b.war&&!a.trade&&!b.trade);
    assert(!guns.links[0][2].war&&!guns.links[1][2].war);
    int firstShot=guns.round;
    advance(guns);advance(guns);advance(guns);
    assert(act(guns,Special,home,home+1,Gun).empty());
    assert(guns.round>firstShot&&a.warStart==firstShot&&b.warStart==firstShot);
    // Capture the rival's last city while a third nation remains in play.
    guns.tiles[other].pop=0;
    battleResult(guns,forecast(guns,home,home+1),true,100,100);
    assert(!towns(guns,1)&&guns.winner<0&&!a.war&&!b.war&&!a.warStart&&!b.warStart);
}
void battles(){
    World w=opening(3);
    front(w);
    auto& a=w.tiles[home];auto& b=w.tiles[home+1];
    Fight f=forecast(w,home,home+1);
    assert(f.attack==47&&f.defense==43&&f.odds==54);
    b.built=1<<Fort;
    assert(forecast(w,home,home+1).odds<f.odds);
    b.built=0;
    w.links[0][1].peace=2;
    battleResult(w,f,true,80,100);
    assert(w.ap==4&&a.army==11&&b.owner==1&&!w.links[0][1].war&&!w.links[1][0].war);
    w.links[0][1].peace=0;
    w.links[0][1].trade=w.links[1][0].trade=6;
    battleResult(w,f,false,40,50);
    assert(w.ap==4&&a.army==4&&b.owner==1&&b.army==4&&b.veteran==1);
    assert(b.pop==2&&b.damage==2&&!w.links[0][1].trade&&!w.links[1][0].trade);
    assert(w.links[0][1].war&&w.links[1][0].war); // A failed attack starts war too.
    assert(!readyCount(a));
    blocked(w,Assault,home,home+1);blocked(w,Delegate,home,home+1);
    battleResult(w,f,true,100,100);
    assert(a.army==4&&b.owner==1&&b.army==4);
    advance(w);advance(w);advance(w);
    battleResult(w,forecast(w,home,home+1),true,75,100);
    assert(w.ap==4&&b.owner==0&&a.army==0&&b.army==3&&b.veteran==1&&b.pop==1&&!readyCount(b));
    battleResult(w,f,true,100,100);
    assert(w.ap==4&&b.army==3); // stale tactical reply
    for(auto mode:{Assault,Delegate}){
        World trial=opening();
        front(trial);
        trial.ap=0;
        order(trial,mode,home,home+1);
        assert(!deployable(trial.tiles[home])&&!trial.ap);
        assert(trial.links[0][1].war&&trial.links[1][0].war);
        assert(trial.civ[0].money==(mode==Delegate?103:115));
    }

    World sweep=opening();
    front(sweep);sweep.rng=1;
    auto& column=sweep.tiles[home];auto& guard=sweep.tiles[home+1];
    column.army=12;guard.pop=0;guard.army=1;
    order(sweep,Assault,home,home+1);
    assert(guard.owner==0&&guard.army>=11&&column.army==0);
    assert(sweep.links[0][1].war&&sweep.links[1][0].war);
    World peaceful=opening();
    front(peaceful);peaceful.tiles[home+1].pop=0;peaceful.civ[0].culture=20;
    peaceful.tiles[home].built|=1<<Temple;
    order(peaceful,Convert,home,home+1);order(peaceful,Convert,home,home+1);
    assert(peaceful.tiles[home+1].owner==0&&!peaceful.civ[0].culture);
    assert(!peaceful.links[0][1].war&&!peaceful.links[1][0].war);
    // Revolts leave independent, defended towns. Claiming one is not free.
    World unrest=opening();
    front(unrest);unrest.active=1;
    auto& breakaway=unrest.tiles[home+1];
    breakaway.loyalty=1;
    order(unrest,Taxes,2);
    advance(unrest);
    assert(unrest.active==0&&breakaway.owner==-1&&breakaway.pop&&breakaway.army);
    blocked(unrest,Claim,home,home+1);
    battleResult(unrest,forecast(unrest,home,home+1),true,70,100);
    assert(breakaway.owner==0&&breakaway.army==7&&towns(unrest,0)==2);
    assert(!unrest.links[0][1].war&&!unrest.links[1][0].war);

    World allies=opening(4,true);
    assert(allies.ally(0,1)&&visible(allies,0,other));
    front(allies);
    blocked(allies,Assault,home,home+1);blocked(allies,Spy,1);
    order(allies,Aid,1);assert(!allies.civ[0].favor);
    // The original seats count even while the enemy retains other cities.
    allies.tiles[allies.home(2)].owner=1;
    assert(goal(allies,0,Domination)==75);
    allies.tiles[allies.home(3)].owner=0;
    assert(goal(allies,0,Domination)==100);
    advance(allies);
    ended(allies,0,Domination);
    assert(allies.ally(allies.winner,1));
}

void settlements(World& w,int count){
    int n=1;
    for(int i=0;i<N&&n<count;++i){
        auto& t=w.tiles[i];
        if(t.owner!=-1||t.terrain==6)continue;
        bool free=true;
        for(int j=0;j<N;++j)if(w.tiles[j].pop&&distance(i,j)<3)free=false;
        if(free){t.owner=0;t.pop=2;t.name=4*n++;t.army=2;}
    }
    assert(towns(w,0)==count);
}
// End-of-turn goals use actual yields. Fixtures set up productive districts,
// then exercise advance() and normal player orders to decide the result.
void productiveCities(World& w,int side){
    int placed=0;
    for(int i=0;i<w.endIndex()&&placed<prosperityCities(w)+12;++i){
        auto& t=w.tiles[i];
        if(!w.inside(i)||t.terrain==6||t.side()>=0||t.pop||originalCapital(w,i))continue;
        t={};t.owner=side;t.pop=5;t.loyalty=90;
        for(int p:{Farm,House,Market,Bank,ExchangeHall,Temple,Cathedral,Monument})
            t.built|=buildingBit(p);
        ++placed;
    }
}
void markTerritory(World& w,int s){
    int n=0;
    for(int i=0;i<w.endIndex()&&n<influenceTarget(w);++i){
        auto& t=w.tiles[i];
        if(w.inside(i)&&t.side()<0&&!t.pop&&!originalCapital(w,i)&&t.terrain!=6){
            t.owner=s;t.cultural=true;++n;
        }
    }
    assert(n==influenceTarget(w));
}
void victories(){
    {
        auto w=opening();auto& c=w.civ[0];
        c.money=c.culture=c.favor=50000;
        settlements(w,4);
        for(auto& t:w.tiles)if(t.owner==0&&t.pop)t.built=buildingBit(School)|buildingBit(Market)|buildingBit(Bank);
        c.tech=1<<Fusion;
        blocked(w,Research,Stars);
        c.tech|=1<<Rocketry;
        order(w,Research,Stars);c.studied=techs[Stars].cost-1;
        advance(w);
        assert(c.knows(Stars)&&w.winner<0&&goal(w,0,Science)==0&&leadingGoal(w,0)!=Science);
        assert(!c.prosperityTurns&&!c.influenceTurns&&!c.concordTurns);
        c.tech=(1<<TechCount)-1;
        advance(w);advance(w);
        assert(w.winner<0&&goal(w,0,Legacy)==0&&raceAlert(w,1).side<0);
    }
    {
        auto w=opening();auto& c=w.civ[0];
        productiveCities(w,0);markTerritory(w,0);
        order(w,Workforce,home,1);assert(!c.prosperityTurns&&!c.influenceTurns);
        advance(w);assert(c.prosperityTurns==1&&c.influenceTurns==1);
        advance(w);
        for(auto& t:w.tiles)if(t.owner==0){t.loyalty=35;t.cultural=false;}
        advance(w);assert(!c.prosperityTurns&&!c.influenceTurns&&w.winner<0);
    }
    {
        auto w=opening();auto& c=w.civ[0];c.culture=50;
        for(int i:{home+2,home+3}){
            w.tiles[i]={};w.tiles[i].seen=17;
            order(w,i==home+2?InfluenceLand:BuyLand,i);
            assert(influencedTiles(w,0)==1);
        }
        auto& field=w.tiles[home+1];field.owner=1;field.army=0;field.specialists={};
        w.tiles[home].built=buildingBit(Temple);
        order(w,Convert,home,home+1);assert(!field.cultural);
        order(w,Convert,home,home+1);assert(field.cultural&&influencedTiles(w,0)==2);
        advance(w);
        auto& enemy=w.tiles[home+2];enemy.owner=1;enemy.cultural=false;enemy.army=3;enemy.district=-1;
        field.army=0;field.specialists={};
        sight(w);order(w,Assault,home+2,home+1);
        assert(field.owner==1&&!field.cultural&&!influencedTiles(w,1));
    }
    {
        auto w=opening(4);auto& c=w.civ[0];c.favor=5000;
        for(int j:{1,2}){
            auto& p=w.links[0][j];p.peace=p.trade=p.open=6;w.links[j][0]=p;
        }
        assert(!leadsPact(w,0));
        advance(w);assert(c.concordTurns==0);
        for(int i=0;i<3;++i)advance(w);
        w.links[0][1].brokered=true;
        w.links[0][3].war=w.links[3][0].war=true;
        advance(w);assert(!c.concordTurns);
        for(int i=0;i<3;++i)advance(w);
        w.links[0][3]=w.links[3][0]={};advance(w);assert(c.concordTurns==1);
        for(int i=0;i<3;++i)advance(w);
        w.links[0][2].open=w.links[2][0].open=0;
        advance(w);assert(c.concordTurns==1);
    }
    {
        World w=opening();auto& c=w.civ[0];
        c.tech=(1<<Rocketry)|(1<<Fusion);c.money=3000;
        blocked(w,Build,home,Moon);
        for(int id=Station;id<=Colony;++id){
            if(id==Colony){
                c.ore=39;blocked(w,Build,home,Colony);
                c.ore=40;order(w,Build,home,id);assert(c.ore==0);
                order(w,Build,home,Farm);assert(c.ore==40);
            }
            order(w,Build,home,id);order(w,Rush,home);
            assert(c.stage==id-Station+1&&w.winner<0);
        }
        advance(w);assert(c.voyage==1);advance(w);
        settlements(w,2);
        w.tiles[home].owner=1;w.tiles[other].owner=0;
        advance(w);assert(c.voyage==1);advance(w);
        w.tiles[home].owner=0;w.tiles[other].owner=1;c.tech|=1<<Stars;
        advance(w);assert(c.voyage==3);advance(w);
        advance(w);assert(c.voyage==5&&w.winner<0);advance(w);
        advance(w);ended(w,0,Space);
    }
    {
        World w=opening(4,true);
        w.round=Limit;w.active=3;
        w.civ[1].culture=1000;w.civ[0].money=30000;w.civ[3].tech=(1<<TechCount)-1;
        advance(w);assert(w.winner==w.players&&w.ending==Draw);
        advance(w);assert(w.round==Limit&&w.ending==Draw);
        blocked(w,Build,home,Fort);
    }
}

std::string bytes(const fs::path& file){
    std::ifstream f(file,std::ios::binary);
    assert(f);
    return {std::istreambuf_iterator<char>(f),{}};
}
void persistence(){
    fs::path dir=fs::path("tmp")/("empire-save-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    assert(fs::create_directories(dir));
    auto one=dir/"one.sav",two=dir/"two.sav";
    {
        auto w=opening();
        const int site=home+3;
        w.tiles[site-1]={};
        auto& t=w.tiles[site];t={};t.owner=0;t.settlers=1;
        t.army=1;t.specialists[Scout-1]=1;t.moved[Scout]=1;t.exploring=1<<Scout;
        t.workers=1;t.builds[0]=2;t.held[Worker]=1;
        sight(w);
        order(w,Settle,site);
        World copy;
        assert(save(w,one.wstring())&&load(copy,one.wstring()));
        const auto& town=copy.tiles[site];
        assert(town.army==3&&town.exploring==(1<<Scout)&&town.moved[Scout]==1&&readyCount(town)==2);
        assert(town.workers==2&&town.builds[0]==2&&town.builds[1]==0&&buildsLeft(town)==4);
        assert(town.held[Worker]==1&&readyCount(town,Worker)==1);
        order(copy,MoveWorker,site,site-1);
        order(copy,MarchOne,site,site-1);
        World resumed;
        assert(save(copy,two.wstring())&&load(resumed,two.wstring()));
        assert(resumed.tiles[site].army==2&&resumed.tiles[site].workers==1);
    }
    {
        auto w=opening(4);
        auto& city=w.tiles[home];
        auto& enemy=w.tiles[home+1];
        enemy.owner=1;enemy.district=-1;city.army=0;city.specialists={};
        w.active=1;w.round=16;sight(w);
        order(w,Assault,home+1,home);
        assert(w.winner<0&&!towns(w,0)&&w.civ[0].lostRound==16);
        w.round=28;
        World resumed;
        assert(save(w,one.wstring())&&load(resumed,one.wstring()));
        const auto& loss=resumed.civ[0];
        assert(loss.lostRound==16&&loss.lostTo==1&&loss.lostCity==home);
        for(int bad=0;bad<4;++bad){
            auto invalid=w;
            if(!bad)invalid.civ[0].lostTo=0;
            if(bad==1)invalid.civ[0].lostRound=29;
            if(bad==2)invalid.civ[0].lostCity=home+1;
            if(bad==3)invalid.civ[2]=w.civ[0];
            assert(save(invalid,two.wstring())&&!load(resumed,two.wstring()));
        }
    }
    {
        auto w=opening();
        int i=toggleExplore(w,home,Scout).destination;
        w.tiles[other].seen|=1;
        w.tiles[other].chartBlocks=w.tiles[other].chartGuards=1;
        World resumed;
        assert(i>=0&&save(w,one.wstring())&&load(resumed,one.wstring()));
        assert(resumed.tiles[i].exploring==(1<<Scout)&&!deployable(resumed.tiles[i]));
        assert(resumed.tiles[other].chartGuards==1&&resumed.tiles[other].chartBlocks==1);
        advance(resumed);advance(resumed);
        assert(!readyCount(resumed.tiles[i])&&deployable(resumed.tiles[i])==1);
        for(int mask:{1<<Worker,1<<Tank,1<<Scout}){
            auto bad=w;
            bad.tiles[i].exploring=mask;
            if(mask==(1<<Scout))bad.tiles[i].fortified=mask;
            assert(save(bad,one.wstring())&&!load(resumed,one.wstring()));
        }
    }
    for(int first=0;first<4;++first){
        World game=opening(4,true);game.first=game.active=first;game.humans=2;
        auto h=starts[first];
        game.tiles[h].governor=true;
        assert(game.human(first)&&game.human((first+1)%4)&&!game.human((first+2)%4));
        assert(game.seat(first)==0&&game.seat((first+1)%4)==1);
        assert(save(game,one.wstring()));
        World resumed;assert(load(resumed,one.wstring())&&resumed.first==first&&resumed.tiles[h].governor);
        int treasury=resumed.civ[first].money;
        advance(resumed);
        assert(resumed.tiles[h].project!=Idle&&resumed.civ[first].money>=treasury);
        assert(resumed.active==(first+1)%4&&resumed.round==1);
        for(int k=1;k<4;++k)advance(resumed);
        assert(resumed.active==first&&resumed.round==2);
        assert(cancelProject(resumed,h,0).empty()&&enqueue(resumed,h,Army).empty());
        advance(resumed);assert(resumed.tiles[h].project==Army);
    }
    {
        World trial=opening(2);
        auto base=output(trial,home);
        order(trial,Workforce,home,2);
        assert(output(trial,home).work>base.work&&output(trial,home).food<base.food);
        blocked(trial,Workforce,home,5);
        auto& mine=trial.tiles[home+1];mine.resource=2;mine.mined=41;
        advance(trial);assert(!mine.resource&&mine.mined==42);
    }
    for(int size:{1,2}){
        World big;start(big,9861,1,4,1,false,1,size);
        auto h=big.home(0);order(big,MoveWorker,h,h+1);order(big,Improve,h+1,Road);
        assert(toggleWorkers(big,h+1).empty());
        assert(enqueue(big,h,Rangers).empty()&&save(big,one.wstring()));
        World recovered;assert(load(recovered,one.wstring())&&recovered.cols==big.cols&&recovered.rows==big.rows);
        assert(recovered.tiles[h].autoWorkers&&buildsLeft(recovered.tiles[h+1])==2);
        assert(recovered.tiles[h+1].workers==1&&recovered.tiles[h+1].improvement==Road);
        assert(recovered.tiles[h].project==Rangers&&save(recovered,two.wstring())&&bytes(two)==bytes(one));
        big.tiles[h].specialists[0]=10;
        assert(save(big,one.wstring())&&!load(recovered,one.wstring()));
    }
    {
        auto trial=opening();
        int field=home+1;
        assert(holdPosition(trial,field,Infantry));
        assert(act(trial,March,home,field,Infantry).empty());
        assert(holdPosition(trial,home,Scout));
        order(trial,MoveWorker,home,field);
        World copy;
        assert(save(trial,one.wstring())&&load(copy,one.wstring()));
        auto& stack=copy.tiles[field];
        assert(stack.moved[Infantry]==1&&stack.held[Infantry]==1&&stack.moved[Worker]==1);
        assert(!readyCount(stack)&&deployable(stack)==1&&!deployable(stack,Worker));
        assert(readyCount(copy.tiles[home])==1&&deployable(copy.tiles[home])==2);
        order(copy,March,field,home);
        assert(stack.army==1&&!deployable(stack)&&!stack.held[Infantry]);
        blocked(copy,MoveWorker,field,home);
        for(int variant=0;variant<6;++variant){
            auto bad=trial;
            if(variant==0)bad.tiles[other].moved[Infantry]=1;
            if(variant==1)bad.tiles[field].moved[Worker]=2;
            if(variant==2)bad.tiles[field].held[Infantry]=2;
            if(variant==3)bad.tiles[home].held[Scout]=-1;
            if(variant==4)bad.tiles[field].autoWorkers=true; // only cities can store automation
            if(variant==5)bad.tiles[field].builds[0]=4;
            assert(save(bad,one.wstring())&&!load(copy,one.wstring()));
            assert(copy.tiles[field].army==1&&copy.tiles[field].moved[Infantry]==1);
        }
    }
    {
        auto trial=opening();
        auto& field=trial.tiles[home+1];field.terrain=0;
        field.army=0;
        order(trial,MoveWorker,home,home+1);order(trial,Improve,home+1,Crops);
        order(trial,Improve,home+1,Road);order(trial,March,home,home+1);
        World copy;assert(save(trial,one.wstring())&&load(copy,one.wstring()));
        assert(!copy.tiles[home].army&&copy.tiles[home].owner==0&&copy.tiles[home+1].paved);
        assert(copy.tiles[home+1].improvement==Crops&&copy.tiles[home+1].workers==1);
        assert(!readyCount(copy.tiles[home+1],Worker)&&buildsLeft(copy.tiles[home+1])==1);
        field.improvement=Road;
        assert(save(trial,one.wstring())&&!load(copy,one.wstring()));
    }
    {
        auto trial=opening();
        World copy;
        int site=home+2;
        trial.tiles[site]={};trial.tiles[site].seen=17;
        assert(act(trial,March,home,site,Scout).empty());
        assert(save(trial,one.wstring())&&load(copy,one.wstring()));
        assert(copy.tiles[site].camp==0&&copy.tiles[site].owner==-1&&troops(copy.tiles[site],Scout)==1);
        trial.tiles[site].owner=1;
        assert(save(trial,one.wstring())&&!load(copy,one.wstring()));
        trial.tiles[site].owner=-1;trial.tiles[site].camp=trial.players;
        assert(save(trial,one.wstring())&&!load(copy,one.wstring()));
    }
    {
        auto trial=opening();
        int town=home+5,plot=town-1,camp=home+2;
        for(int i:{town,plot,camp}){trial.tiles[i]={};trial.tiles[i].seen=17;}
        trial.tiles[town].owner=0;trial.tiles[town].pop=2;
        order(trial,BuyLand,plot);
        assert(trial.tiles[plot].district==town);
        trial.tiles[home].settlers=1;
        order(trial,MoveSettler,home,camp);
        World restored;
        assert(save(trial,one.wstring())&&load(restored,one.wstring()));
        assert(restored.tiles[plot].district==town);
        auto& field=restored.tiles[camp];
        assert(field.owner==-1&&field.side()==0&&field.settlers==1&&!deployable(field,Settler));
        for(int invalid:{plot,other,N}){
            trial.tiles[plot].district=invalid;
            assert(save(trial,one.wstring())&&!load(restored,one.wstring()));
            assert(restored.tiles[plot].district==town);
        }
    }
    {
        auto trial=opening();
        for(int tech:{Tools,Steel,Engines,Rocketry})assert(enqueueTech(trial,tech).empty());
        trial.civ[0].studied=8;
        assert(fortifyGroup(trial,home,Scout));
        advance(trial); // Both policies belong to the inactive seat here.
        assert(enqueueTech(trial,Writing).empty());
        World copy;
        assert(save(trial,one.wstring())&&load(copy,one.wstring())&&copy.active==1);
        assert(copy.civ[0].researchQueue==trial.civ[0].researchQueue&&copy.civ[0].studied==trial.civ[0].studied);
        assert(queuedTech(copy.civ[1],1)==Writing&&queuedTech(copy.civ[0],4)==Rocketry);
        advance(copy);
        auto& city=copy.tiles[home];
        assert(city.fortified==(1<<Scout)&&!readyCount(city,Scout)&&readyCount(city)==2);
        assert(fortifyGroup(copy,home,Scout)&&readyCount(city)==3);
        for(int variant=0;variant<6;++variant){
            auto bad=trial;
            auto& nation=bad.civ[0];
            if(variant==0)nation.researchQueue[0]=-1; // Gap before Steel.
            if(variant==1)nation.researchQueue[1]=Tools;
            if(variant==2)nation.researchQueue[0]=Writing; // Missing prerequisite.
            if(variant==3)nation.researchQueue[3]=TechCount;
            if(variant==4)bad.tiles[home].fortified=1<<Worker;
            if(variant==5)bad.tiles[home].fortified=1<<Tank; // No tanks present.
            if(variant<4)assert(!validResearch(nation));
            assert(save(bad,one.wstring())&&!load(copy,one.wstring()));
            assert(!city.fortified&&copy.active==0&&queuedTech(copy.civ[0],4)==Rocketry);
        }
    }
    {
        int town=home+5,bay=town+1;
        auto trial=coastalVillage(town);
        assert(act(trial,Improve,town,Fishery,bay).empty());
        World restored;
        assert(save(trial,one.wstring())&&load(restored,one.wstring()));
        const auto& water=restored.tiles[bay];
        assert(water.terrain==6&&water.owner==0&&water.district==town&&water.improvement==Fishery);
        assert(output(restored,town).food==output(trial,town).food);
        for(int variant=0;variant<9;++variant){
            auto bad=trial;
            auto& tile=bad.tiles[bay];
            if(variant==0)tile.improvement=Road;
            if(variant==1)tile.improvement=Crops;
            if(variant==2)tile.district=other;
            if(variant==3)tile.district=town-1; // Friendly shore, not a city.
            if(variant==4)tile.terrain=4; // A fishery cannot sit on land.
            if(variant==5)tile.workers=1;
            if(variant==6)tile.owner=-1;
            if(variant==7)tile.district=-1;
            if(variant==8)tile.paved=true;
            assert(save(bad,one.wstring())&&!load(restored,one.wstring()));
            assert(water.owner==0&&water.district==town&&water.improvement==Fishery);
        }
    }
    {
        auto academy=opening();
        auto& c=academy.civ[0];
        c.tech|=1<<Writing;c.money=500;
        academy.tiles[home].built|=buildingBit(Barracks)|buildingBit(Garrison);
        order(academy,Build,home,WarCollege);order(academy,Rush,home);
        World restored;
        assert(save(academy,one.wstring())&&load(restored,one.wstring()));
        assert(restored.civ[0].officers&&armyLimit(restored,0)==6&&restored.tiles[home].has(WarCollege));
        c.officers=false;
        assert(save(academy,one.wstring())&&!load(restored,one.wstring()));
        c.officers=true;academy.tiles[home].built=0;
        assert(save(academy,one.wstring())&&load(restored,one.wstring())&&restored.civ[0].officers);
        c.tech=0; // The academy may be lost, its prerequisite cannot.
        assert(save(academy,one.wstring())&&!load(restored,one.wstring()));
        assert(restored.civ[0].officers&&armyLimit(restored,0)==6);
    }
    {
        auto war=opening();front(war);
        battleResult(war,forecast(war,home,home+1),false,40,50);
        war.round+=truceDelay;
        order(war,Peace,1);
        advance(war);
        World resumed;
        assert(save(war,one.wstring())&&load(resumed,one.wstring()));
        assert(resumed.links[0][1].war&&resumed.links[1][0].war&&resumed.links[0][1].offer==2);
        assert(resumed.links[0][1].warStart==1&&resumed.links[1][0].warStart==1);
        for(int variant=0;variant<9;++variant){
            auto bad=war;
            auto& left=bad.links[0][1];auto& right=bad.links[1][0];left.offer=0;
            if(variant==0){right.war=false;right.warStart=0;}
            if(variant==1)left.trade=right.trade=1;
            if(variant==2)left.peace=right.peace=1;
            if(variant==3)right.offer=1; // Trade proposal during war.
            if(variant==4){bad.links[0][0].war=true;bad.links[0][0].warStart=bad.round;}
            if(variant==5)left.warStart=right.warStart=0;
            if(variant==6)left.warStart=right.warStart=bad.round+1;
            if(variant==7)right.warStart=bad.round;
            if(variant==8)left.war=right.war=false;
            assert(save(bad,one.wstring())&&!load(resumed,one.wstring()));
            assert(resumed.links[0][1].war&&resumed.links[1][0].war&&resumed.links[0][1].offer==2);
        }
        order(resumed,Peace,0);
        assert(!resumed.links[0][1].war&&!resumed.links[1][0].war);
    }
    {
        auto trial=opening();
        trial.tiles[home].veteran=2;
        assert(promote(trial,home,2).empty()&&promote(trial,home,4).empty());
        World restored;
        assert(save(trial,one.wstring())&&load(restored,one.wstring()));
        assert(restored.tiles[home].veteran==2&&restored.tiles[home].traits==6);
        assert(!promote(restored,home,1).empty());
        for(int variant=0;variant<4;++variant){
            auto bad=trial;
            auto& force=bad.tiles[home];
            if(variant==0)force.traits=-1;
            if(variant==1)force.traits=8;
            if(variant==2)force.veteran=1;
            if(variant==3){force.army=0;force.specialists={};}
            assert(save(bad,one.wstring())&&!load(restored,one.wstring()));
            assert(restored.tiles[home].veteran==2&&restored.tiles[home].traits==6);
        }
    }
    World source=opening(4);
    notify(source,0,"An emissary says \"peace\" at Port \\ Vesper");
    order(source,Trade,1);
    order(source,Build,home,Farm);
    advance(source);
    assert(save(source,one.wstring()));
    auto pristine=bytes(one);
    World copy=opening();
    assert(load(copy,one.wstring())&&save(copy,two.wstring())&&bytes(two)==pristine);
    // A matching save checksum still requires a valid late tile record.
    World bad=source;
    bad.tiles[(bad.rows-1)*Cols+bad.cols-1].owner=bad.players;
    assert(save(bad,one.wstring()));
    for(const auto& blob:{bytes(one),pristine.substr(0,pristine.size()-5),pristine+"!",std::string("EMPIRES-0\n"),std::string(384*1024+1,'x')}){
        std::ofstream(one,std::ios::binary)<<blob;
        assert(!load(copy,one.wstring())&&save(copy,two.wstring())&&bytes(two)==pristine);
    }
    // Restoring the RNG and pending proposals must replay the same season.
    for(World* w:{&source,&copy}){
        order(*w,Trade,0);
        for(int turn=0;w->round<6&&turn<24;++turn)advance(*w);
        assert(w->round==6);
        assert(std::any_of(w->tiles.begin(),w->tiles.end(),[](const Tile& t){return t.disaster>0;}));
    }
    assert(save(source,one.wstring())&&save(copy,two.wstring())&&bytes(one)==bytes(two));
    fs::remove(one);fs::remove(two);fs::remove(dir);
}
}
#include "tactics_test.inl"
#include "exploration_test.inl"
#include "race_test.inl"
#include "borders_test.inl"
#include "storage7_test.inl"
#include "storage8_test.inl"
#include "storage12_test.inl"
#include "storage13_test.inl"
#include "storage14_test.inl"
#include "origins_test.inl"
#include "contact_test.inl"
#include "siege_test.inl"
#include "disaster_test.inl"
#include "graduate_test.inl"
#include "naval_test.inl"
#include "naval12_test.inl"
#include "ranged_test.inl"
#include "sorties_test.inl"
#include "air12_test.inl"
#include "tiers_test.inl"
#include "roster_test.inl"
#include "worker_coverage_test.inl"
#include "desert_test.inl"
#include "supply_test.inl"
#include "trade_access_test.inl"
#include "settlement.inl"
#include "settlement_test.inl"
int main(int argc,char** argv){
    if(argc>1&&std::string(argv[1])=="--roster-saves"){
        campaignSaveChecks(argc,argv);
        return 0;
    }
    tacticsChecks();
    explorationTests();
    raceTests();
    borderTests();
    storage7Tests();
    storage8Tests();
    storage12Tests();
    storage13Tests();
    storage14Tests();
    originsTests();
    contactTests();
    siegeTests();eliteTests();mobilizationTests();
    disasterTests();
    graduateTests();
    navalTests();
    naval12Tests();
    rangedTests();
    sortieTests();
    air12Tests();
    tierTests();
    tradeAccessTests();
    rosterTests();
    workerCoverageTests();
    desertTests();
    if(argc>=8){
        World imported;
        assert(load(imported,fs::path(argv[7]).wstring()));
        for(const auto& tile:imported.tiles){
            assert(tile.ship<0&&!tile.hull&&!tile.sailed&&!tile.fighters&&!tile.bombers&&!tile.intercepted);
            assert(!tile.has(Shelter)&&!tile.has(WeatherNet));
            for(int k=0;k<Worker;++k)assert(!tile.graduates[k]&&!tile.movedGrads[k]);
        }
        std::cout<<"Imported 1.6 campaign.\n";
    }
    supplyTests();
    foundingCrews();
    settlementTests();
    if(argc>=7){
        World imported;
        assert(load(imported,fs::path(argv[6]).wstring()));
        for(const auto& row:imported.links)for(const auto& treaty:row)assert(!treaty.open&&treaty.offer!=3);
        for(const auto& tile:imported.tiles)assert(!tile.has(Bank)&&!tile.has(Factory));
        std::cout<<"Imported 1.5 campaign with closed borders.\n";
    }
    if(argc>=6){
        World imported;
        assert(load(imported,fs::path(argv[5]).wstring()));
        for(auto& c:imported.civ)assert(!c.lostRound&&c.lostCity==-1&&c.lostTo==-1);
        assert(std::any_of(imported.tiles.begin(),imported.tiles.end(),[](const Tile& t){return t.exploring!=0;}));
        std::cout<<"Imported 1.4 campaign with active exploration.\n";
    }
    if(argc>=5){
        World imported;
        assert(load(imported,fs::path(argv[4]).wstring()));
        for(auto& t:imported.tiles)assert(!t.exploring);
        std::cout<<"Imported 1.3 campaign with auto exploration off.\n";
    }
    auto legacyDefaults=[](const World& w){
        for(const auto& row:w.links)for(const auto& treaty:row)assert(!treaty.war&&!treaty.warStart);
        for(const auto& c:w.civ)assert(!c.officers);
        for(const auto& t:w.tiles)assert(!t.traits);
    };
    if(argc>=4){
        World v3;
        assert(load(v3,fs::path(argv[3]).wstring()));
        legacyDefaults(v3);
        assert(v3.cols==47&&v3.rows==31&&v3.round==4);
        assert(std::any_of(v3.tiles.begin(),v3.tiles.end(),[](const Tile& t){return t.pop&&queueSize(t)>0;}));
        for(const auto& c:v3.civ)assert(validResearch(c)&&researchSize(c)<=1);
        for(const auto& t:v3.tiles){
            assert(!t.autoWorkers&&!t.settlers&&!t.fortified);
            assert(buildsLeft(t)==3*t.workers);
            for(int k=0;k<Units;++k)assert(readyCount(t,k)==troops(t,k));
        }
        int origin=v3.home(v3.active),field=origin+1;
        int oldSize=v3.tiles[origin].army;
        assert(oldSize>3&&armyLimit(v3,v3.active)==3);
        v3.tiles[field]={};v3.tiles[field].owner=v3.active;
        order(v3,March,origin,field);
        assert(v3.tiles[origin].army==oldSize-3&&readyCount(v3.tiles[origin])==oldSize-3);
        assert(v3.tiles[field].army==3&&!readyCount(v3.tiles[field]));
        std::cout<<"Imported a Vast 1.2 save with city production and fresh movement.\n";
    }
    if(argc>=3){
        World v2;
        assert(load(v2,fs::path(argv[2]).wstring()));
        legacyDefaults(v2);
        assert(v2.cols==47&&v2.rows==31&&v2.round==4);
        for(const auto& t:v2.tiles)assert(!t.paved&&!t.autoWorkers&&!t.settlers);
        assert(troops(v2.tiles[v2.home(0)],Tank)==2);
        std::cout<<"Imported a Vast 1.1 save with trained tanks.\n";
    }
    if(argc>=2){
        World restored;
        assert(load(restored,fs::path(argv[1]).wstring()));
        legacyDefaults(restored);
        assert(restored.cols==19&&restored.rows==13);
        for(int s=0;s<restored.players;++s){
            int h=capital(restored,s);if(h>=0)assert(restored.tiles[h].workers==1);
        }
        for(const auto& t:restored.tiles)assert(troops(t,Infantry)==t.army&&!t.autoWorkers&&!t.settlers);
        std::cout<<"Imported a classic 1.0 save with its armies and one field worker per surviving capital.\n";
    }
    {
        World single=opening();
        blocked(single,March,home+1,home);
        trainOfficers(single,0,6);
        assert(check(single,March,home+1,home).empty());
        order(single,March,home+1,home);
        assert(single.tiles[home+1].army==0&&single.tiles[home+1].owner==0&&single.tiles[home].army==4);
    }
    {
        auto game=opening();
        game.tiles[home+2]={};game.tiles[home+2].seen=17;
        int money=game.civ[0].money;
        assert(act(game,March,home,home+2,Scout).empty());
        assert(game.tiles[home+2].owner==-1&&game.tiles[home+2].side()==0&&game.civ[0].money==money);
    }
    openMarches();unitTurns();fortifiedGroups();workerTurns();workerAutomation();groupOrders();neutralGround();cityQueues();researchQueues();roadNetwork();maps();armyProgression();armyCapacity();fieldArmies();settlers();coastalWorks();terrainBenefits();expansion();cities();relations();veteranRewards();wartimeDiplomacy();battles();victories();persistence();
    std::cout<<"Passed 1200 worlds, individual moves and holds, automatic workers, improvements, production, military academies and limits, mixed formations, counters, orders, research, diplomacy, tactical outcomes, five victories, round-limit draws and save recovery.\n";
}
