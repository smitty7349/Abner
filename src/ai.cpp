#include "game.h"
namespace riven {
static void playFlags(Game& g,int s){
    const auto& own=g.flags[s];
    const auto& prize=g.flags[!s];
    auto* carrier=g.get(prize.carrier);
    auto* thief=g.get(own.carrier);
    auto* guard=g.find(s,Raider)?g.find(s,Tank):nullptr;
    auto* escort=g.find(s,Gunship);
    if(carrier&&!escort)for(auto& e:g.all)if(e.side==s&&e.up()&&e.k==Raider&&e.id!=carrier->id){
        escort=&e;
        break;
    }
    for(auto& e:g.all){
        if(e.side!=s||!e.up()||!trainedUnit(e.k))continue;
        if(&e==carrier){
            e.setStance(Stance::Defense);
            g.command(e,own.home);
            continue;
        }
        if(e.k==Engineer||e.k==Ferry)continue;
        // Both flag positions are public. Only focus a rival we can see.
        if((own.dropped||thief)&&!(carrier&&e.k==ShieldPack)){
            if(thief&&thief->sight==2&&g.canHit(e,*thief))g.command(e,own.p,false,thief->id);
            else g.command(e,own.p);
        }else if(carrier&&(&e==escort||e.k==ShieldPack||e.k==Jet)){
            g.command(e,carrier->p,false,carrier->id);
        }else if(&e==guard){
            g.command(e,own.home);
        }else{
            // Keep a second group near the far stand for the next pickup.
            V p=carrier?prize.home:prize.p;
            g.command(e,p+unit(e.id*2.4f)*(runner(e)?1.5f:4.f));
        }
    }
}
static void playHill(Game& g,int s){
    V hill=g.beacons[2].p;
    V shore=g.nav.snap(hill+V{0,s?-4.f:4.f},Sea);
    for(auto& e:g.all){
        if(e.side!=s||!e.up()||!trainedUnit(e.k)||e.k==Engineer||e.k==Ferry)continue;
        // Ground orders request the automatic ferry. Raiders use the reef.
        // Ships on the larger maps can cover the ring from just outside it.
        V p=hill+unit(e.id*2.4f)*(2.f+float(e.id%5));
        if(e.type().domain==Sea)p=shore;
        if(dist(e.p,hill)<Beacon::radius-1&&!e.plane())e.setStance(Stance::Defense);
        if(e.orders.empty()||dist(e.orders.front().p,p)>1)g.command(e,p,false,0,false,2);
    }
}
static void playSiege(Game& g,int s,Entity& hq){
    auto* enemy=g.find(!s,HQ);
    if(enemy&&enemy->sight!=2)enemy=nullptr;
    V goal=enemy?enemy->p:g.nav.home(!s);
    if(!hq.fixed){
        hq.setStance(Stance::Defense);
        if(!hq.reboot&&hq.orders.empty()&&dist(hq.p,g.nav.home(s))>4)g.command(hq,g.nav.home(s));
    }
    auto* guard=g.find(s,Tank);
    auto* scout=!hq.fixed&&!enemy?g.find(s,Jet):nullptr;
    for(auto& e:g.all){
        if(e.side!=s||!e.up()||!trainedUnit(e.k)||e.k==Engineer||e.k==Ferry)continue;
        if(&e==scout){
            if(e.orders.empty())g.command(e,g.beacons[(g.team[s].turn/5)%5].p);
            continue;
        }
        Entity* threat=nullptr;
        if(dist(e.p,hq.p)<20){
            for(auto& a:g.all)if(a.side!=s&&a.sight==2&&dist(a.p,hq.p)<18&&g.canHit(e,a)){
                threat=&a;
                break;
            }
        }
        if(threat)g.command(e,threat->p,false,threat->id);
        else if((&e==guard&&g.team[s].units>5)||e.k==Truck)g.command(e,hq.p+unit(e.id*2.4f)*6);
        else if(enemy&&g.canHit(e,*enemy))g.command(e,goal,false,enemy->id);
        else g.command(e,goal+unit(e.id*2.4f)*4);
    }
}
static void recruitFrontier(Game& g,int s,float save){
    // Limit each AI's commitments over a twenty-minute match. Count jobs
    // already in production so concurrent sites share one reinforcement budget.
    const bool easy=g.difficulty==Difficulty::Easy;
    const int limit=easy?12:g.difficulty==Difficulty::Hard?24:18;
    auto& t=g.team[s];
    int total=0,ground=0,air=0,sea=0;
    std::array<int,ShieldPack+1> count{};
    auto include=[&](Kind k){
        ++total;++count[k];
        if(spec[k].domain==Air)++air;
        else if(spec[k].domain==Sea)++sea;
        else if(k!=Engineer)++ground;
    };
    for(auto& e:g.all)if(e.side==s&&e.hp>0){
        if(trainedUnit(e.k))include(e.k);
        for(Kind k:e.queue)include(k);
    }
    for(auto& e:g.all){
        if(total>=limit)break;
        if(e.side!=s||!e.up()||!e.queue.empty()||(easy&&(t.turn+e.id)%3))continue;
        Kind k;
        if(e.k==Factory){
            if(count[Raider]<2||count[Raider]*3<ground)k=Raider;
            else if(ground>=5&&!count[Truck])k=Truck;
            else if(ground>=6&&!easy&&!count[ShieldPack])k=ShieldPack;
            else if(t.core&&ground>=7&&count[Arty]*6<ground)k=Arty;
            else k=Tank;
        }else if(e.k==Field&&air<limit/4)k=air>=2&&!count[Jet]?Jet:Gunship;
        else if(e.k==Yard&&sea<2&&ground>=4)k=sea&&t.core?Ship:Cruiser;
        else continue;
        if(t.metal>=save+spec[k].cost&&t.freePower()>=drain(k)&&g.enqueue(e,k).empty())include(k);
    }
}
static void playFrontier(Game& g,int s,V base){
    // The strongest opposing side sets the strength needed to take each
    // outpost. Count allies already dispatched, including those still en route.
    constexpr int island=4;
    std::array<int,5> rival{},assigned{},support{};
    for(int i=0;i<5;++i)for(int side=0;side<g.players;++side)if(side!=s)
        rival[i]=max(rival[i],g.beacons[i].weight[side]);
    Entity* threat=nullptr;
    for(auto& a:g.all)if(a.side!=s&&a.up()&&a.type().damage&&g.seen(a,s)==2&&dist(a.p,base)<18&&
        (!threat||sq(a.p-base)<sq(threat->p-base)))threat=&a;
    int guards=0;
    for(auto& e:g.all){
        if(e.side!=s||!e.up()||!trainedUnit(e.k)||e.k==Engineer||e.k==Ferry)continue;
        if(threat&&guards<2&&dist(e.p,base)<30&&g.canHit(e,*threat)){
            g.command(e,threat->p,false,threat->id);
            ++guards;
            continue;
        }
        if(e.type().domain==Sea){
            // Cover E from the nearest approach. The four inland bases
            // have no reliable water access.
            if(e.orders.empty())g.command(e,g.beacons[island].p,false,0,false,island);
            continue;
        }
        int goal=0;
        float best=-1e9f;
        for(int i=0;i<5;++i){
            if(i==island&&e.type().domain==Land)continue;
            const auto& b=g.beacons[i];
            float d=dist(e.p,b.p);
            float score=-d/g.nav.scale;
            if(d<Beacon::radius||(!e.orders.empty()&&e.orders.front().beacon==i))score+=32;
            if(e.plane()){
                score+=(rival[i]?100:0)+15*min(4,b.weight[s]+assigned[i])-75*support[i];
            }else{
                // Leave a guard, reinforce ties and spread excess strength.
                // An overwhelming rival should not draw the whole army.
                int need=min(6,rival[i]+1)-assigned[i];
                score+=need>0?110:-30+need*24;
                if(b.owner!=s)score+=b.owner<0?45:30;
                if(i==s)score+=35;
                if(i==island&&!assigned[i])score+=55;
                if(rival[i]&&need>0&&(b.owner==s||b.weight[s]))score+=70;
            }
            if(score>best){best=score;goal=i;}
        }
        if(e.plane())++support[goal];
        else assigned[goal]+=captureWeight(e.k,e.fixed);
        const auto& b=g.beacons[goal];
        bool holding=dist(e.p,b.p)<Beacon::radius-1;
        e.setStance(holding&&b.owner==s?Stance::Defense:e.type().damage?Stance::Attack:Stance::Balanced);
        // Stable slots share navigation fields and avoid restarting a trip
        // every time the AI reassesses the map.
        V p=b.p+unit(e.id*2.4f)*(2.f+float(e.id%5));
        if(e.orders.empty()?holding:e.orders.front().beacon==goal||dist(e.orders.front().p,p)<1)continue;
        g.command(e,p,false,0,false,goal);
    }
}
void Game::bot(int s){
    Side& t=team[s];
    int turn=t.turn++;
    const bool easy=difficulty==Difficulty::Easy,hard=difficulty==Difficulty::Hard;
    t.think=time+(easy?5.5f:hard?1.4f:2.5f)/rate();
    V base=nav.home(s);
    auto point=[&](int i){return beacons[s?4-i:i].p;};
    auto* hq=find(s,HQ);
    if(!hq)return;
    const bool hill=mode==MatchMode::Hill,siege=mode==MatchMode::Siege,frontier=mode==MatchMode::Frontier;
    int workers=0;
    for(auto& e:all)if(e.side==s&&e.k==Engineer&&e.up())++workers;
    bool expand=hard&&find(s,Factory,false)&&t.freePower()>1&&t.metal>=spec[Engineer].cost;
    if((!workers||(workers<2&&expand))&&hq->queue.empty())enqueue(*hq,Engineer);

    // A fixed HQ can restore nearby power. Only send a hover engineer offshore.
    auto builder=[&](Kind k,V p)->Entity*{
        if(k==Power&&hq->fixed&&dist(hq->p,p)<=reactorReach)return hq;
        Entity* nearest=nullptr;
        for(auto& e:all)if(e.side==s&&e.k==Engineer&&e.up()&&e.orders.empty()&&
            (!nearest||sq(p-e.p)<sq(p-nearest->p)))nearest=&e;
        if(nearest)return nearest;
        if(!hq->reboot&&hq->builds()&&hq->orders.empty()&&dist(p,base)<=15&&nav.coast(p)>0)return hq;
        return nullptr;
    };
    bool buildingPower=false;
    for(auto& e:all)if(e.side==s&&e.hp>0&&e.progress<1){
        if(e.k==Power)buildingPower=true;
        // Replace a lost builder on an unfinished site before buying another.
        auto* previous=get(e.builder);
        if(!previous||(!previous->fixed&&(previous->orders.empty()||previous->orders.front().focus!=e.id))){
            auto* b=builder(e.k,e.p);
            if(b){
                e.builder=b->id;
                if(!b->fixed)command(*b,e.p,false,e.id);
            }
        }
    }
    float save=0;
    bool placed=false;
    auto build=[&](Kind k,V p){
        auto* b=builder(k,p);
        if(!b)return false;
        if(t.metal<spec[k].cost){save=max(save,spec[k].cost);return false;}
        return place(*b,k,p,true).empty();
    };
    if(!buildingPower&&(t.powerWait||t.freePower()<4)){
        for(V site: {V{24,106},V{22,90},V{30,108},V{18,92},V{46,108},V{12,102},V{38,88}})
            if(build(Power,nav.local(site,s))){placed=true;break;}
        // Use other open sites as the base expands or loses buildings.
        for(int z=114;z>=86&&!placed&&!save;z-=6)
            for(int x=6;x<84&&!placed&&!save;x+=6)
                placed=build(Power,nav.local({float(x),float(z)},s));
    }
    struct Site{Kind k;V p;};
    const Site yard{Yard,{34,75}},airfield{Field,{36,107}};
    bool airFirst=hill||frontier;
    const Site sites[]={{Mine,{20,98}},{Factory,{40,100}},{Mine,{46,79}},{Mine,{58,97}},
                        airFirst?airfield:yard,airFirst?yard:airfield,
                        {Core,{17,107}},{Radar,{50,98}},{Flak,{32,90}},
                        {ShieldHub,siege?V{38,94}:V{34,96}}};
    for(auto site:sites){
        if(placed||save>0)break;
        V p=site.k==Yard?harbor[s]:nav.local(site.p,s);
        if(site.k==Mine&&site.p.x==46)p=seams[s*seamsPerSide+1];
        if(site.k==Mine){
            bool taken=false;
            for(auto& e:all)if(e.hp>0&&e.k==Mine&&sq(e.p-p)<1)taken=true;
            if(taken)continue;
        }else if(find(s,site.k,false))continue;
        placed=build(site.k,p);
    }
    if(siege&&!hq->fixed&&!placed&&!save&&!find(s,Depot,false))
        placed=build(Depot,nav.local({24,100},s));
    if(hard&&!placed&&!save&&t.core){
        // Pick an additional open seam near our shore before adding a second line.
        int mines=0,factories=0;
        for(auto& e:all)if(e.side==s&&e.hp>0){mines+=e.k==Mine;factories+=e.k==Factory;}
        if(mines<5){
            V next{};float best=1e9f;
            for(auto p:seams){
                bool free=true;
                for(auto& e:all)if(e.k==Mine&&e.hp>0&&sq(e.p-p)<1)free=false;
                float d=sq(p-base);
                if(free&&d<best){best=d;next=p;}
            }
            if(best<1e9f)placed=build(Mine,next);
        }
        if(!placed&&!save&&factories<2)placed=build(Factory,nav.local({53,106},s));
        if(!placed&&!save&&!find(s,Depot,false))build(Depot,nav.local({26,88},s));
    }
    if(frontier){
        recruitFrontier(*this,s,save);
        playFrontier(*this,s,base);
        return;
    }
    const Kind plan[3][8]={{Tank,Raider,Truck,Tank,Raider,Arty,Tank,Truck},
        {Boat,Cruiser,Boat,Sub,Boat,Cruiser,Ship,Boat},{Gunship,Jet,Gunship,Jet,Bomber,Gunship,Jet,Gunship}};
    for(auto& e:all)if(e.side==s&&e.k!=HQ&&e.up()&&producer(e.k)&&e.queue.empty()){
        if(easy&&(turn+e.id)%3)continue;
        Kind k=Gunship;
        if(e.k==Yard&&t.core&&t.metal>=save+spec[Leviathan].cost&&!find(s,Leviathan))k=Leviathan;
        else if(e.k!=Leviathan){
            int col=e.k-Factory;
            k=plan[col][(turn/2+col+s)%8];
            if(e.k==Factory&&(hill||mode==MatchMode::Flags)&&
                (!find(s,Raider)||(hill&&!find(s,Ferry))||k==Truck))k=Raider;
            if(hill&&e.k==Field&&!find(s,Ferry))k=Ferry;
            if((hill||siege)&&e.k==Yard&&(k==Boat||k==Sub))k=t.core?Ship:Cruiser;
            if(siege&&t.core){
                if(k==Raider)k=Arty;
                if(k==Gunship)k=Bomber;
            }
            if(e.k==Factory&&t.units>=7&&!find(s,ShieldPack)&&!easy)k=ShieldPack;
            if(heavy(k)&&!t.core)k=product(e.k,0);
        }
        if(t.metal>=save+spec[k].cost&&t.freePower()>=drain(k))enqueue(e,k);
    }
    if(mode==MatchMode::Flags)return playFlags(*this,s);
    if(hill)return playHill(*this,s);
    if(siege)return playSiege(*this,s,*hq);
    int wave=turn/5;
    for(auto& e:all){
        if(e.side!=s||!e.up()||!e.mobile()||e.k==Engineer||e.k==Ferry||e.k==HQ)continue;
        if(!e.orders.empty()&&turn%6!=0)continue;
        if(e.k==ShieldPack){
            Entity* buddy=nullptr;
            for(auto& u:all)if(u.side==s&&u.up()&&(u.k==Tank||u.k==Leviathan||u.k==Ship)&&
                (!buddy||sq(u.p-e.p)<sq(buddy->p-e.p)))buddy=&u;
            if(buddy){command(e,buddy->p,false,buddy->id);continue;}
        }
        int target=4;
        if(e.type().domain==Sea) target=turn<5?1:((e.id+wave)%4==0?1:(turn<11?2:3));
        if(e.k==Raider)target=turn<4?4:((wave+e.id)%2==0?2:0);
        if(e.plane())target=turn<5?1:((wave+e.id)%2?2:4);
        if(turn>=9&&e.type().domain==Land&&e.id%3==1)target=0;
        V p=point(target);
        if(hard){
            // Redistribute squads toward unattended or contested public objectives.
            int best=100000;
            for(int i=0;i<5;i++){
                auto& b=beacons[s?4-i:i];
                if(e.type().domain==Sea&&i!=1&&i!=3)continue;
                if(e.type().domain==Land&&i!=0&&i!=4)continue;
                int score=int(dist(e.p,b.p))+(b.owner==s?125:0)-(b.contested?75:0);
                if(b.contested)score+=clamp(b.weight[s]-b.weight[!s],-4,4)*13;
                for(auto& ally:all)if(ally.side==s&&ally.up()&&ally.id!=e.id&&
                    !ally.orders.empty()&&sq(ally.orders.front().p-b.p)<81)score+=29;
                if(score<best){best=score;p=b.p;}
            }
        }
        bool pressure=easy?time>420:hard?t.held>=3||time>480:turn>=12;
        if(pressure&&(e.k==Bomber||e.k==Ship||e.id%4==0||t.held>=4))p=nav.home(!s);
        // Once the opening ends, leave a garrison instead of sending every
        // reinforcement into a captured, uncontested inland ring.
        if(mode==MatchMode::Classic&&time>=opening&&e.type().domain==Land){
            auto& outpost=beacons[s?0:4];
            if(outpost.owner==s&&outpost.weight[s]>outpost.weight[!s]+6&&e.id%3!=1)
                p=nav.home(!s);
        }
        if(dist(e.p,base)<22)for(auto& a:all)if(a.side!=s&&a.sight==2&&dist(a.p,base)<17&&canHit(e,a)){
            p=a.p;break;
        }
        command(e,p+unit(e.id*2.34f)*3);
    }
}
}
