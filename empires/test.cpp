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
World opening(int players=2,bool teams=false){
    World w;
    start(w,51703,0,players,players,teams,1);
    return w;
}
void order(World& w,Action a,int i,int j=0){
    int before=w.ap;
    auto reason=act(w,a,i,j);
    if(!reason.empty())std::cerr<<"Order "<<a<<" ("<<i<<","<<j<<") failed: "<<reason<<std::endl;
    assert(reason.empty()&&w.ap==before-(a!=Research&&a!=Build));
}
void blocked(World& w,Action a,int i,int j=0){
    int ap=w.ap,cash=w.civ[w.active].money;
    auto why=check(w,a,i,j);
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
    auto& city=w.tiles[home];auto& edge=w.tiles[field];
    city.veteran=2;city.ready=Ranger;
    order(w,March,home,field);
    assert(city.army==0&&city.owner==0&&city.workers==1&&!city.veteran&&city.ready==-1);
    assert(edge.army==11&&troops(edge,Ranger)==2&&troops(edge,Scout)==2&&edge.veteran==2);
    blocked(w,March,home,field);
    order(w,MarchOne,field,home);assert(edge.army==10&&city.army==1);
    order(w,MarchReserve,field,home);assert(edge.army==1&&city.army==10);
    blocked(w,MarchReserve,field,home);
    edge.veteran=1;edge.specialists={0,0,1,0};
    assert(act(w,March,field,home,Tank).empty()&&city.army==11&&troops(city,Tank)==1);
    assert(!edge.army&&!edge.veteran&&troops(edge,Tank)==0);

    // An unprotected capital has no defensive roll, even behind walls.
    w=opening();
    auto& unguarded=w.tiles[home];auto& raider=w.tiles[field];
    unguarded.army=0;unguarded.specialists={};unguarded.built=1<<Fort;
    raider.owner=1;raider.seen|=34;unguarded.seen|=34;raider.veteran=1;w.active=1;
    auto rng=w.rng;
    auto f=forecast(w,field,home);
    assert(f.odds==100&&!f.defense);
    w.links[1][0].peace=1;blocked(w,Assault,field,home);w.links[1][0].peace=0;
    blocked(w,Delegate,field,home);
    order(w,Assault,field,home);
    assert(unguarded.owner==1&&unguarded.army==1&&unguarded.workers==1&&unguarded.pop==3);
    assert(unguarded.veteran==1&&w.rng==rng&&w.winner==1&&w.ending==Domination);

    w=opening();
    auto& base=w.tiles[home];auto& foe=w.tiles[field];
    foe.owner=1;w.links[0][1].trade=w.links[1][0].trade=4;
    battleResult(w,forecast(w,home,field,-1,false,true),true,100,0);
    assert(foe.army==1&&base.army==9&&foe.owner==0&&w.links[0][1].opinion==-22&&!w.links[1][0].trade);
    foe.owner=1;
    battleResult(w,forecast(w,home,field,-1,true),true,100,0);
    assert(foe.army==8&&base.army==1);
    foe.owner=1;base.veteran=2;
    battleResult(w,forecast(w,home,field),false,0,0);
    assert(!base.army&&!base.veteran&&foe.owner==1);
}

void groupOrders(){
    auto w=opening();w.ap=1;w.civ[0].money=0;
    auto& target=w.tiles[home];target.army=23;target.specialists={};
    std::vector<int> sources={home+1,home+2,home+3,home+4,home+Cols+2,home+Cols+3};
    for(int i:sources){auto& t=w.tiles[i];t={};t.seen=17;t.owner=0;t.army=1;}
    w.tiles[home+3].workers=1;
    auto batch=sources;batch.insert(batch.end(),{home,home+1,other,-1,N,home+6});
    auto& distantForce=w.tiles[home+6];distantForce={};distantForce.owner=0;distantForce.army=1;distantForce.seen=17;
    auto preview=gather(w,home,batch,Infantry,false);
    assert(preview.moved==6&&preview.skipped==1&&preview.exposed==6&&preview.stack.army==29);
    assert(w.ap==1&&target.army==23&&w.tiles[home+1].army==1);
    auto denied=w;denied.ap=0;
    assert(!gather(denied,home,batch,-1,true).moved&&denied.tiles[home].army==23);
    assert(!gather(w,other,batch,-1,true).moved&&!gather(w,home,batch,Worker,true).moved&&w.ap==1);
    auto limited=w;limited.tiles[home].army=98;
    std::reverse(batch.begin(),batch.end());
    auto last=gather(limited,home,batch,-1,true);
    assert(last.moved==1&&last.stack.army==99&&last.skipped==6&&last.sources.front()==home+1);
    auto merged=gather(w,home,batch,Infantry,true);
    assert(!w.ap&&target.army==29&&fieldAttack(w,target)==fieldAttack(w,preview.stack)&&merged.sources==preview.sources);
    for(int i:sources)assert(!w.tiles[i].army&&w.tiles[i].owner==0);
    assert(w.tiles[home+3].workers==1&&distantForce.army==1&&!w.civ[0].money);
    auto& adjacentForce=w.tiles[home+1];adjacentForce.owner=-1;adjacentForce.camp=0;adjacentForce.army=3;adjacentForce.specialists[Scout-1]=2;
    target.army=1;target.veteran=0;adjacentForce.veteran=1;w.ap=3;
    assert(moveRange(w,home+1,-1,MarchReserve)==7&&moveRange(w,home+1,-1)==4);
    auto march=reinforcement(w,home+1,home,Infantry,March);
    auto partial=gather(w,home,batch,Infantry,true);
    assert(partial.moved==1&&target.veteran==1&&march.veteran==target.veteran&&troops(adjacentForce,Scout)==2);
    auto rest=gather(w,home,{home+1},-1,true);
    assert(rest.moved==2&&!rest.exposed&&adjacentForce.camp<0&&adjacentForce.owner<0&&troops(target,Scout)==2);
    target.army=99;
    assert(!gather(w,home,{home+6},-1,true).moved&&w.ap==1);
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
    blocked(w,Settle,field);blocked(w,Improve,field,Road);blocked(w,Fortify,field);
    blocked(w,BuyLand,field);blocked(w,InfluenceLand,field);blocked(w,MoveWorker,home,field);
    auto combined=reinforcement(w,home,field,-1,March);
    assert(fieldAttack(w,combined)>fieldAttack(w,camp));
    order(w,March,home,field);
    assert(camp.army==10&&camp.specialists==combined.specialists&&camp.owner==-1);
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
    g.army=98;g.camp=0;g.seen=17;auto result=reinforcement(full,home,field,-1,March);
    order(full,March,home,field);
    assert(g.army==99&&full.tiles[home].army==9&&g.specialists==result.specialists);
    blocked(full,March,home,field);
}
void cityQueues(){
    auto w=opening();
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
    assert(line.workers==2&&line.project==Scouts&&queueSize(line)==2&&!line.works);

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
    assert(!city.project&&!city.works&&city.workers==2&&troops(city,Scout)==8);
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
    blocked(full,Rush,home);
    order(full,MoveWorker,home,home+1);
    advance(full);advance(full);
    assert(paused.workers==6&&paused.project==Fort&&queueSize(paused)==1);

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
void roadNetwork(){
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
    w.tiles[home+4].pop=1;w.tiles[home+8].pop=1;
    blocked(w,March,home,home+5);
    w.civ[0].money=23;blocked(w,Pave,home,home+4);
    w.civ[0].money=60;w.tiles[home+3].disaster=1;blocked(w,Pave,home,home+4);
    assert(!w.tiles[home+1].road());w.tiles[home+3].disaster=0;
    order(w,Pave,home,home+4);order(w,Pave,home+4,home+8);
    assert(w.civ[0].money==12&&w.tiles[home+8].workers==1&&!w.tiles[home].workers);
    assert(w.tiles[home+1].paved&&w.tiles[home+1].improvement==Crops);
    blocked(w,Pave,home+8,home+4);
    Routes r(w,home,4);
    assert(r.cost[home+8]==8&&r.path(home+8).size()==9);
    assert(!r.previous[home+9]&&!roadLink(w,home,home+2));
    blocked(w,March,home,home+9);
    w.tiles[home+3].improvement=NoWork;
    blocked(w,March,home,home+8);
    w.tiles[home+3].improvement=Road;
    order(w,March,home,home+8);
    assert(w.tiles[home+8].army==10&&!w.tiles[home].army);
    order(w,MoveWorker,home+8,home);
    auto trial=opening();
    for(int i=1;i<=3;++i){auto& t=trial.tiles[home+i];t={};t.seen=17;}
    blocked(trial,MoveWorker,home,home+3);
    for(int j:nearTiles(home+3))if(j!=home+2)trial.tiles[j].terrain=6;
    trial.tiles[home+2].seen=1;blocked(trial,AdvanceLine,home,home+3);
    trial.tiles[home+2].seen=17;trial.tiles[home+2].owner=1;
    blocked(trial,AdvanceLine,home,home+3);
    trial.tiles[home+2].owner=-1;
    order(trial,AdvanceLine,home,home+3);
    assert(trial.tiles[home+3].army==10&&trial.tiles[home+2].owner==-1&&trial.civ[0].money==103);
}

void expansion(){
    World w=opening();
    int edge=-1,nearby=-1,site=-1;
    for(int a:nearTiles(home))for(int b:nearTiles(a))for(int c:nearTiles(b))
        if(distance(home,b)==2&&distance(home,c)==3&&w.tiles[b].terrain!=6&&w.tiles[c].terrain!=6)
            {edge=a;nearby=b;site=c;}
    assert(site>=0);
    blocked(w,Claim,home,home);assert(check(w,Claim,edge,nearby).empty());blocked(w,Claim,home,N);
    blocked(w,Settle,edge);assert(check(w,March,home,nearby).empty());blocked(w,Fortify,home);
    order(w,Rally,edge);
    assert(w.tiles[edge].army==10&&w.tiles[home].army==1);
    order(w,Claim,edge,nearby);
    order(w,MarchReserve,edge,nearby);
    order(w,Claim,nearby,site);
    assert(w.ap==0&&w.tiles[site].owner==0&&w.tiles[nearby].army==8&&w.civ[0].money==91);
    blocked(w,Settle,site);
    // Research and city production are available between orders.
    order(w,Research,Tools);order(w,Build,home,Farm);
    advance(w);
    assert(w.active==1&&w.round==1&&w.tiles[home].works>0);
    blocked(w,Build,home,Fort);
    advance(w);
    assert(w.active==0&&w.round==2&&w.ap==4);
    int funds=w.civ[0].money,ore=w.civ[0].ore;
    order(w,Settle,site);
    assert(towns(w,0)==2&&w.tiles[site].pop==1&&w.tiles[site].name!=w.tiles[home].name);
    assert(w.civ[0].money==funds-45&&w.civ[0].ore==ore-5);
    order(w,Fortify,nearby);
    order(w,Muster,site);
    assert(w.tiles[nearby].army==10&&w.tiles[site].army==1+recruit(w,0));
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
    outpost.owner=0;outpost.pop=3;outpost.army=10;
    c.tech|=1<<Sailing;
    blocked(w,March,home,starts[2]);
    t.built|=1<<Harbor;outpost.built|=1<<Harbor;
    order(w,March,home,starts[2]);
    assert(!t.army&&outpost.army==20);
}

void fieldArmies(){
    for(int size:{1,2})for(int climate=0;climate<3;++climate)for(int seed=1;seed<=80;++seed){
        World w;start(w,seed,climate,4,1,false,1,size);
        assert(w.cols==widths[size]&&w.rows==heights[size]);
        std::vector<int> visit{w.home(0)};bool seen[N]{};seen[visit[0]]=true;
        for(size_t n=0;n<visit.size();++n)for(int i:nearTiles(visit[n]))
            if(!seen[i]&&w.tiles[i].terrain!=6){visit.push_back(i);seen[i]=true;}
        for(int i=0;i<N;++i){
            auto& t=w.tiles[i];assert(seen[i]==(t.terrain!=6));
            if(!w.inside(i))assert(t.terrain==6&&!t.seen&&t.owner<0&&!visible(w,0,i));
        }
        for(int side=0;side<4;++side){
            int h=w.home(side);auto& t=w.tiles[h];
            assert(seen[h]&&land(w,side)==7&&capital(w,side)==h&&t.workers==1);
            assert(troops(t,Infantry)==6&&troops(t,Scout)==2&&troops(t,Ranger)==2);
            bool iron=false,grain=false,coast=false;
            for(int j:nearTiles(h)){
                iron|=w.tiles[j].resource==2;grain|=w.tiles[j].resource==1;coast|=w.tiles[j].terrain==4;
            }
            assert(iron&&grain&&coast);
        }
        if(seed==1){
            World race=w;
            race.civ[0].tech|=1<<Fusion;race.civ[0].stage=2;race.civ[0].ore=45;
            race.civ[0].money=2000;
            order(race,Build,race.home(0),Colony);auto& town=race.tiles[race.home(0)];
            assert(price(race,town)==3*race.scaled(360));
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
        assert(g.workers==1&&g.army==1&&!sample.tiles[home].workers);
        order(sample,Improve,field,work);blocked(sample,Improve,field,work);
        order(sample,MoveWorker,field,home);
        assert(!g.workers&&g.improvement==work&&sample.civ[0].money==107);
        auto now=income(sample,0);
        if(work==Crops)assert(now.food==previous.food+2);
        if(work==Sawmill)assert(now.work==previous.work+2);
        if(work==Road)assert(now.money==previous.money+2&&moveRange(sample,field,-1)==range&&roadLink(sample,field,home));
        if(work==Quarry)assert(now.ore==previous.ore+2);
    }
    w.civ[0].tech=(1<<Steel)|(1<<Engines);
    for(int k=0;k<Units;++k){
        World game=w;auto& a=game.tiles[home];int before=troops(a,k),n=batch(game,0,k);
        order(game,Build,home,training[k]);assert(troops(a,k)==before);
        for(int round=0;round<20&&a.project;++round){advance(game);advance(game);}
        assert(!a.project&&troops(a,k)==before+n&&game.civ[0].stage==0);
        order(game,Build,home,training[k]);order(game,Rush,home);
        assert(troops(a,k)==before+2*n);
        if(k==Worker)continue;
        int qty=troops(a,k),army=a.army;
        assert(act(game,March,home,field,k).empty()&&a.army==army-qty);
        assert(troops(game.tiles[field],k)==qty+(k==Infantry));
        assert(game.tiles[home].workers==1);
        order(game,Rally,home);
        assert(troops(a,k)==qty&&a.army==army);
    }
    World crowded=opening();auto& full=crowded.tiles[home];
    full.workers=6;blocked(crowded,Build,home,Workers);
    full.army=96;blocked(crowded,Build,home,Army);blocked(crowded,Muster,home);
    order(crowded,Build,home,Scouts);full.works=projects[Scouts].cost-1;
    full.army=98;blocked(crowded,Rush,home);
    advance(crowded);advance(crowded);assert(full.project==Scouts&&price(crowded,full)==0);
    order(crowded,March,home,field);order(crowded,Rush,home);
    assert(full.army==3&&troops(full,Scout)==3&&full.ready==Scout);
    World explore=opening();
    assert(moveRange(explore,home,Scout)==7&&moveRange(explore,home,Infantry)==4);
    assert(act(explore,March,home,field,Scout).empty());
    int frontier=-1;
    for(int j:nearTiles(field))if(explore.tiles[j].owner<0&&explore.tiles[j].terrain!=6)frontier=j;
    assert(frontier>=0&&act(explore,AdvanceLine,field,frontier,Scout).empty());
    assert(troops(explore.tiles[frontier],Scout)==2&&explore.tiles[field].army==1);
    for(int j=0;j<N;++j)if(explore.inside(j)&&distance(j,frontier)<=3)assert(visible(explore,0,j));
    World game=opening();auto& a=game.tiles[home];auto& b=game.tiles[field];
    b.owner=1;b.terrain=0;b.army=6;b.workers=1;
    assert(!act(game,Assault,home,field,Worker).empty());
    auto attack=forecast(game,home,field,Scout);
    battleResult(game,attack,true,50,100);
    assert(b.owner==0&&b.army==1&&troops(b,Scout)==1&&b.workers==1);
    assert(a.army==8&&troops(a,Scout)==0&&troops(a,Ranger)==2&&a.workers==1);
    game=opening();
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
    left.army=21;left.specialists={4,4,4,4};right.army=20;right.specialists={4,4,4,4};
    battleResult(game,forecast(game,home,field,-1,true),false,50,50);
    for(int k=Scout;k<Worker;++k)assert(troops(left,k)==2&&troops(right,k)==2);
    assert(left.army==11&&right.army==10);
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
    auto& t=w.tiles[home+1];
    t.owner=defender;t.pop=3;t.army=8;t.loyalty=75;t.name=5;t.terrain=0;
    w.tiles[home].army=11;
    w.tiles[home].specialists={}; // exercise the infantry reference odds
}
void battles(){
    World w=opening(3);
    front(w);
    auto& a=w.tiles[home];auto& b=w.tiles[home+1];
    Fight f=forecast(w,home,home+1);
    assert(f.attack==11&&f.defense==11&&f.odds==50);
    b.built=1<<Fort;
    assert(forecast(w,home,home+1).odds<f.odds);
    b.built=0;
    w.links[0][1].peace=2;
    battleResult(w,f,true,80,100);
    assert(w.ap==4&&a.army==11&&b.owner==1);
    w.links[0][1].peace=0;
    w.links[0][1].trade=w.links[1][0].trade=6;
    battleResult(w,f,false,40,50);
    assert(w.ap==3&&a.army==4&&b.owner==1&&b.army==4&&b.veteran==1);
    assert(b.pop==2&&b.damage==2&&!w.links[0][1].trade&&!w.links[1][0].trade);
    battleResult(w,forecast(w,home,home+1),true,75,100);
    assert(w.ap==2&&b.owner==0&&a.army==0&&b.army==3&&b.veteran==1&&b.pop==1);
    battleResult(w,f,true,100,100);
    assert(w.ap==2&&b.army==3); // stale tactical reply
    for(auto mode:{Assault,Delegate}){
        World trial=opening();
        front(trial);
        order(trial,mode,home,home+1);
        assert(trial.civ[0].money==(mode==Delegate?103:115));
    }

    World sweep=opening();
    front(sweep);sweep.rng=1;
    auto& column=sweep.tiles[home];auto& guard=sweep.tiles[home+1];
    column.army=60;guard.pop=0;guard.army=1;
    order(sweep,Assault,home,home+1);
    assert(guard.owner==0&&guard.army>=59&&column.army==0);
    World peaceful=opening();
    front(peaceful);peaceful.tiles[home+1].pop=0;peaceful.civ[0].culture=20;
    peaceful.tiles[home].built|=1<<Temple;
    order(peaceful,Convert,home,home+1);order(peaceful,Convert,home,home+1);
    assert(peaceful.tiles[home+1].owner==0&&!peaceful.civ[0].culture);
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

    World allies=opening(4,true);
    assert(allies.ally(0,1)&&visible(allies,0,other));
    front(allies);
    blocked(allies,Assault,home,home+1);blocked(allies,Spy,1);
    order(allies,Aid,1);assert(!allies.civ[0].favor);
    // Capturing the last rival city eliminates the final enemy team.
    for(auto& t:allies.tiles)if(t.owner>=2)t=Tile{};
    front(allies,3);
    battleResult(allies,forecast(allies,home,home+1),true,60,100);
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
void victories(){
    {
        World w=opening();settlements(w,3);
        w.civ[0].money=2099;
        assert(goal(w,0,Wealth)<100);
        advance(w);ended(w,0,Wealth);
    }
    {
        World w=opening();settlements(w,4);
        for(auto& t:w.tiles)if(t.owner==0&&t.pop)t.built=1<<School;
        auto& c=w.civ[0];
        c.tech=1<<Fusion;
        blocked(w,Research,Stars);
        c.tech|=1<<Rocketry;
        order(w,Research,Stars);c.studied=techs[Stars].cost-1;
        advance(w);ended(w,0,Science);
    }
    {
        World w=opening();w.civ[0].culture=1299;
        advance(w);ended(w,0,Culture);
    }
    {
        World w=opening(3);
        w.civ[0].favor=99;
        for(int j=1;j<=2;++j){
            auto& p=w.links[0][j];p.peace=2;p.trade=2;w.links[j][0]=p;
        }
        advance(w);ended(w,0,Council);
    }
    {
        World w=opening();auto& c=w.civ[0];
        c.tech=(1<<Rocketry)|(1<<Fusion);c.money=3000;
        blocked(w,Build,home,Moon);
        for(int id=Station;id<=Colony;++id){
            if(id==Colony){
                c.ore=39;blocked(w,Build,home,Colony);
                c.ore=40;order(w,Build,home,Colony);assert(c.ore==0);
                order(w,Build,home,Army);assert(c.ore==40);
            }
            order(w,Build,home,id);order(w,Rush,home);
            assert(c.stage==id-Station+1);
        }
        ended(w,0,Space);
    }
    {
        World w=opening(4,true);
        w.round=Limit;w.active=3;
        w.civ[1].culture=1000;w.civ[0].culture=1000;w.civ[3].culture=1100;
        advance(w);ended(w,0,Legacy);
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
        order(resumed,Build,h,Army);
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
        order(big,Build,h,Rangers);assert(save(big,one.wstring()));
        World recovered;assert(load(recovered,one.wstring())&&recovered.cols==big.cols&&recovered.rows==big.rows);
        assert(recovered.tiles[h+1].workers==1&&recovered.tiles[h+1].improvement==Road);
        assert(recovered.tiles[h].project==Rangers&&save(recovered,two.wstring())&&bytes(two)==bytes(one));
        big.tiles[h].specialists[0]=10;
        assert(save(big,one.wstring())&&!load(recovered,one.wstring()));
    }
    {
        auto trial=opening();
        auto& field=trial.tiles[home+1];field.terrain=0;
        order(trial,MoveWorker,home,home+1);order(trial,Improve,home+1,Crops);
        order(trial,Improve,home+1,Road);order(trial,March,home,home+1);
        World copy;assert(save(trial,one.wstring())&&load(copy,one.wstring()));
        assert(!copy.tiles[home].army&&copy.tiles[home].owner==0&&copy.tiles[home+1].paved);
        assert(copy.tiles[home+1].improvement==Crops&&copy.tiles[home+1].workers==1);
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
        assert(copy.tiles[site].camp==0&&copy.tiles[site].owner==-1&&troops(copy.tiles[site],Scout)==2);
        trial.tiles[site].owner=1;
        assert(save(trial,one.wstring())&&!load(copy,one.wstring()));
        trial.tiles[site].owner=-1;trial.tiles[site].camp=trial.players;
        assert(save(trial,one.wstring())&&!load(copy,one.wstring()));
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
    bad.tiles.back().owner=bad.players;
    assert(save(bad,one.wstring()));
    for(const auto& blob:{bytes(one),pristine.substr(0,pristine.size()-5),pristine+"!",std::string("EMPIRES-0\n"),std::string(200001,'x')}){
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
int main(int argc,char** argv){
    if(argc==3){
        World v2;
        assert(load(v2,fs::path(argv[2]).wstring()));
        assert(v2.cols==47&&v2.rows==31&&v2.round==4);
        for(const auto& t:v2.tiles)assert(!t.paved);
        assert(troops(v2.tiles[v2.home(0)],Tank)==2);
        std::cout<<"Imported a Vast 1.1 save with trained tanks.\n";
    }
    if(argc>=2){
        World restored;
        assert(load(restored,fs::path(argv[1]).wstring()));
        assert(restored.cols==19&&restored.rows==13);
        for(int s=0;s<restored.players;++s){
            int h=capital(restored,s);if(h>=0)assert(restored.tiles[h].workers==1);
        }
        for(const auto& t:restored.tiles)assert(troops(t,Infantry)==t.army);
        std::cout<<"Imported a classic 1.0 save with its armies and one field worker per surviving capital.\n";
    }
    {
        World single=opening();
        assert(check(single,March,home+1,home).empty());
        order(single,March,home+1,home);
        assert(single.tiles[home+1].army==0&&single.tiles[home+1].owner==0&&single.tiles[home].army==11);
    }
    {
        auto game=opening();
        game.tiles[home+2]={};game.tiles[home+2].seen=17;
        int money=game.civ[0].money;
        assert(act(game,March,home,home+2,Scout).empty());
        assert(game.tiles[home+2].owner==-1&&game.tiles[home+2].side()==0&&game.civ[0].money==money);
    }
    openMarches();groupOrders();neutralGround();cityQueues();roadNetwork();maps();fieldArmies();expansion();cities();relations();battles();victories();persistence();
    std::cout<<"Passed 720 worlds, workers, improvements, production, mixed formations, counters, orders, research, diplomacy, tactical outcomes, seven endings and save recovery.\n";
}
