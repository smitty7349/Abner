// Ships occupy the water independently of the coastal district below them.
int launchWater(const World& w,int city){
    if(!w.inside(city)||!w.tiles[city].pop||w.tiles[city].owner<0)return -1;
    int neutral=-1;
    for(int i:w.nearTiles(city)){
        const auto& t=w.tiles[i];
        if(!w.inside(i)||t.terrain!=6||t.ship>=0)continue;
        if(t.owner==w.tiles[city].owner)return i;
        if(t.owner<0&&neutral<0)neutral=i;
    }
    return neutral;
}
static bool navalEnemy(const World& w,int side){
    return side>=0&&!w.ally(w.active,side)&&w.links[w.active][side].war;
}

// Detection belongs to the viewer. Hidden contacts are deliberately absent
// from both the player's route preview and the computer's target list.
bool shipVisible(const World& w,int side,int i){
    if(!visible(w,side,i))return false;
    const auto& t=w.tiles[i];
    if(t.ship<0)return false;
    if(!t.submerged||side<0||w.ally(side,t.ship))return true;
    for(int y=max(0,i/Cols-2);y<=min(w.rows-1,i/Cols+2);++y)
        for(int x=i%Cols-2;x<=i%Cols+2;++x){
            int j=w.index(x,y);if(j<0)continue;
            const auto& unit=w.tiles[j];
            if(w.ally(side,unit.ship)&&w.distance(i,j)<=(unit.vessel==Destroyer?2:1))return true;
        }
    return false;
}

static void reassignMines(World& w,int from,int to){
    for(auto& t:w.tiles)if(t.mineParent==from){
        t.mineParent=to;
        if(to<0)t.mine=-1;
    }
}
// Only the vessel travels. Fisheries, mines, sovereignty, surveys and
// temporary damage to coastal infrastructure belong to the water hex.
static void swapVessel(Tile& a,Tile& b){
    using std::swap;
    swap(a.ship,b.ship);swap(a.vessel,b.vessel);swap(a.hull,b.hull);
    swap(a.sailed,b.sailed);swap(a.submerged,b.submerged);
    swap(a.cargo,b.cargo);swap(a.cargoGrads,b.cargoGrads);
    swap(a.cargoRank,b.cargoRank);swap(a.cargoTraits,b.cargoTraits);
    swap(a.deckFighters,b.deckFighters);swap(a.deckTorpedoes,b.deckTorpedoes);
    swap(a.usedDeckFighters,b.usedDeckFighters);swap(a.usedDeckTorpedoes,b.usedDeckTorpedoes);
    swap(a.intercepted,b.intercepted);swap(a.aaSpent,b.aaSpent);
    swap(a.jammed,b.jammed);swap(a.radarBoost,b.radarBoost);
}
static void clearVessel(World& w,Tile& b){
    if(b.vessel==Minelayer)reassignMines(w,int(&b-w.tiles.data()),-1);
    Tile empty;
    swapVessel(b,empty);
}
static string hitShip(World& w,Tile& b){
    if(--b.hull>0)return "Ship hit. "+to_string(b.hull)+" hull left";
    const int lost=count(b.cargo),planes=b.deckFighters+b.deckTorpedoes;
    clearVessel(w,b);
    if(lost)return "Transport sunk with "+to_string(lost)+" troops";
    if(planes)return "Carrier sunk with "+to_string(planes)+" aircraft";
    return "Ship sunk";
}
static bool nearShore(const World& w,int i){
    for(int j:w.nearTiles(i))if(w.inside(j)&&w.tiles[j].terrain!=6)return true;
    return false;
}
// Record predecessors so each crossed hex can resolve mines and hidden
// submarines at execution. Prefer a clear route to a mined destination.
struct SeaRoute {
    std::array<int,N> prev{};
    std::vector<int> water;
    SeaRoute(const World& w,int from){
        prev.fill(-1);prev[from]=from;water.push_back(from);
        int p=w.tiles[from].vessel;
        size_t first=0;
        for(int step=0;step<shipSpeed(p)&&first<water.size();++step){
            const size_t end=water.size();
            for(;first<end;++first){
                int at=water[first];
                if(at!=from&&navalEnemy(w,w.tiles[at].mine))continue;
                for(int i:w.nearTiles(at)){
                    if(prev[i]>=0||!visible(w,w.active,i))continue;
                    const auto& t=w.tiles[i];
                    if(t.terrain!=6||shipVisible(w,w.active,i))continue;
                    if(t.owner>=0&&!w.ally(w.active,t.owner)&&!w.links[w.active][t.owner].open&&!navalEnemy(w,t.owner))continue;
                    if(p==Galley&&!nearShore(w,i))continue;
                    prev[i]=at;water.push_back(i);
                }
            }
        }
    }
};
static int cannonReach(int p,bool ship){
    if(p==Battleship)return 4;
    if(p==PatrolBoat)return ship?2:1;
    if(!ship)return 0;
    if(p==Frigate)return 3;
    if(p==Cruiser||p==Submarine)return 2;
    if(p==Galley||p==Privateer||p==Destroyer)return 1;
    return 0;
}
static string fleetReady(const World& w,int from,int to){
    if(w.winner>=0)return "Campaign complete";
    if(!w.inside(from)||w.tiles[from].ship!=w.active)return "Choose your ship";
    const auto& a=w.tiles[from];
    if(a.sailed)return "Ship already acted this turn";
    if(a.usedDeckFighters||a.usedDeckTorpedoes)return "Flight deck in use. Sail next turn";
    if(!visible(w,w.active,to))return "Choose a visible hex";
    return "";
}
string sailCheck(const World& w,int from,int to){
    if(auto why=fleetReady(w,from,to);!why.empty())return why;
    if(from==to)return "Choose another hex";
    const auto& target=w.tiles[to];
    const int p=w.tiles[from].vessel,d=w.distance(from,to);
    bool ship=shipVisible(w,w.active,to);
    if(ship||target.terrain!=6){
        if(ship&&!navalEnemy(w,target.ship))return "Can only fire on a ship at war with you";
        if(!ship&&(!navalEnemy(w,target.side())||!target.army))return "Choose water or an enemy army at war with you";
        int range=cannonReach(p,ship);
        if(!range)return ship?"This ship is unarmed. Use Q for support":"Use a patrol boat or battleship for shore fire";
        if(p==Frigate&&d==1)return "Frigates fire at range 2 or 3";
        if(d>range)return "Maximum weapon range is "+to_string(range);
        if(!ship&&target.army<2)return "Bombardment must leave one defender";
        return "";
    }
    if(d>shipSpeed(p))return "Sail up to "+to_string(shipSpeed(p))+" hexes";
    if(SeaRoute(w,from).prev[to]<0)return p==Galley?"Galleys hug the shore. Check coastal route":
        "No clear route. Check visibility, ships, borders and mines";
    return "";
}

string sail(World& w,int from,int to){
    auto why=sailCheck(w,from,to);
    if(!why.empty())return why;
    auto& a=w.tiles[from];auto& b=w.tiles[to];
    string where=" at hex "+to_string(w.hexNumber(to))+".";
    if(shipVisible(w,w.active,to)||b.terrain!=6){
        int defender=b.ship>=0?b.ship:b.side();
        int damage=(a.vessel==Battleship||a.vessel==Submarine||
                    (a.vessel==Destroyer&&b.vessel==Submarine))?2:1;
        a.sailed=true;a.submerged=false;
        string event;
        if(b.ship>=0){
            while(damage--&&b.ship>=0)event=hitShip(w,b);
        }else{
            int lost=min(damage,b.army-1);
            retain(b,b.army-lost);
            if(b.ready>=0&&!troops(b,b.ready))b.ready=-1;
            event="Naval bombardment removed "+to_string(lost)+(lost==1?" troop":" troops");
        }
        hostilities(w,w.active,defender);
        notify(w,defender,event+where);notify(w,w.active,event+where);
    }else{
        SeaRoute route(w,from);
        std::vector<int> path;
        for(int i=to;i!=from;i=route.prev[i])path.push_back(i);
        int last=from;
        string event="Ship arrived";
        for(auto it=path.rbegin();it!=path.rend();++it){
            auto& contact=w.tiles[*it];
            if(contact.ship>=0){
                contact.submerged=a.submerged=false;
                event="Submarine contact. Stopped";
                notify(w,contact.ship,"Submarine spotted at hex "+to_string(w.hexNumber(*it))+".");
                break;
            }
            last=*it;
        }
        a.sailed=true;
        auto& dest=w.tiles[last];
        if(last!=from){
            if(a.vessel==Minelayer)reassignMines(w,from,last);
            swapVessel(a,dest);
        }
        if(navalEnemy(w,dest.mine)){
            int owner=dest.mine;
            dest.mine=dest.mineParent=-1;
            event="Mine triggered. "+hitShip(w,dest);
            notify(w,owner,event+where);
        }
        notify(w,w.active,event+" at hex "+to_string(w.hexNumber(last))+".");
    }
    sight(w);
    return "";
}

// Loading a manifest borrows ordinary formation splits and merges. This
// preserves academy training and rank without making passengers into guards.
static void take(World&,int,int);
static Ranks embarkation(const Tile& beach,int kind,int roomLeft){
    if(kind>=0)return column(beach,kind,March,roomLeft);
    Ranks soldiers=column(beach,-1,March);
    // Give ready marines priority, then sample the other types proportionally.
    int marines=min(roomLeft,soldiers[Marine]);
    soldiers[Marine]=0;
    soldiers=portion(soldiers,roomLeft-marines);
    soldiers[Marine]=marines;
    return soldiers;
}
static string amphibiousCheck(const World& w,const Tile& vessel,const Tile& beach,int kind){
    if(beach.terrain==6)return "Choose an adjacent beach";
    if(kind< -1||kind>=Worker)return "Only military units can embark";
    const int aboard=count(vessel.cargo);
    if(!aboard){
        if(beach.side()!=w.active)return "Load from a friendly coast first";
        if(!count(embarkation(beach,kind,3)))return "No troops with moves left";
        return "";
    }
    if(beach.army+aboard>armyLimit(w,w.active))return "No room for the entire landing party";
    if(beach.side()!=w.active){
        if(beach.pop||beach.army||beach.workers||beach.settlers)return "Land on an unoccupied beach";
        if(beach.owner>=0&&!navalEnemy(w,beach.owner))return "Landing requires your land, neutral land or war";
        if(aboard==vessel.cargo[Ram]+vessel.cargo[Walker])return "Siege equipment needs an escort to land here";
    }
    return "";
}
static string transferPassengers(World& w,Tile& vessel,int to,int kind){
    auto& beach=w.tiles[to];
    Tile party;
    if(!count(vessel.cargo)){
        auto ranks=embarkation(beach,kind,3);
        transferRanks(beach,party,ranks);
        vessel.cargo=ranks;vessel.cargoGrads=party.graduates;
        vessel.cargoRank=party.veteran;vessel.cargoTraits=party.traits;
        return "Embarked "+to_string(party.army)+" troops. Cargo is lost if sunk";
    }
    applyRanks(party,vessel.cargo);party.graduates=vessel.cargoGrads;
    party.veteran=vessel.cargoRank;party.traits=vessel.cargoTraits;
    if(navalEnemy(w,beach.owner)){
        hostilities(w,w.active,beach.owner);
        notify(w,beach.owner,"Enemy landing at hex "+to_string(w.hexNumber(to))+".");
        take(w,to,w.active);
    }else if(beach.owner<0)beach.camp=w.active;
    transferRanks(party,beach,vessel.cargo);
    if(vessel.cargo[Marine])beach.guard=min(10,beach.guard+2);
    string result="Landed "+to_string(count(vessel.cargo))+" troops";
    if(vessel.cargo[Marine])result+=". Marines grant +2 defense";
    vessel.cargo={};vessel.cargoGrads={};
    vessel.cargoRank=vessel.cargoTraits=0;
    return result;
}

string fleetHint(const Tile& ship){
    switch(ship.vessel){
    case Galley:return "Coast only. Ram at range 1.";
    case Transport:return count(ship.cargo)?"Q + shore to land "+to_string(count(ship.cargo))+" troops.":"Q + troops to load 3. Lost if sunk.";
    case Frigate:return "Broadside at range 2 or 3.";
    case Privateer:return "Q + hostile fishery or road to raid.";
    case Tender:return "Q + adjacent ship to repair 1 hull.";
    case Destroyer:return "Sonar 2. Q + mine to sweep.";
    case Submarine:return ship.submerged?"Diving. Torpedo at range 2.":"Q + own hex to dive. Range 2.";
    case Cruiser:return "Fleet air defense and guns at 2.";
    case Battleship:return "Heavy fire at range 4. Damage 2.";
    case Carrier:return "Q + airbase to board. Lost if sunk.";
    case Minelayer:return "Q + home water. Two mines max.";
    default:return "Ship fire 2. Shore fire 1.";
    }
}
string fleetSpecialCheck(const World& w,int from,int to,int kind){
    if(auto why=fleetReady(w,from,to);!why.empty())return why;
    const auto& a=w.tiles[from];const auto& b=w.tiles[to];
    if(a.vessel==Submarine){
        if(from!=to)return "Select the submarine itself to dive";
        if(a.submerged)return "Already submerged. Torpedo fire reveals this boat";
        return "";
    }
    if(w.distance(from,to)!=1)return "Choose an adjacent hex";
    switch(a.vessel){
    case Transport:return amphibiousCheck(w,a,b,kind);
    case Privateer:
        if(!navalEnemy(w,b.owner)||(!b.road()&&b.improvement!=Fishery))return "Choose an enemy coastal road or fishery during war";
        if(b.raid)return "Already raided";
        if((b.ship>=0&&!w.ally(w.active,b.ship))||b.army)return "Guards protect this route";
        break;
    case Tender:
        if(!w.ally(w.active,b.ship)||b.vessel==Tender)return "Choose another friendly vessel, excluding tenders";
        if(b.hull>=hullMax(b.vessel))return "Already at full hull";
        break;
    case Destroyer:
        if(!navalEnemy(w,b.mine))return "Choose an enemy sea mine during war";
        break;
    case Minelayer:{
        if(b.owner!=w.active||b.terrain!=6||b.mine>=0||b.ship>=0)return "Choose empty, owned water";
        int mines=0;
        for(const auto& t:w.tiles)if(t.mineParent==from)++mines;
        if(mines>=2)return "Two active mines per minelayer";
        break;
    }
    case Carrier:
        if(!b.pop||!b.has(Airbase)||b.owner!=w.active||b.damage)return "Choose a working friendly airbase";
        if(a.deckFighters+a.deckTorpedoes>=2)return "Both deck berths occupied";
        if(aircraft(b,Fighters)<=flown(b,Fighters)&&aircraft(b,TorpedoBomber)<=flown(b,TorpedoBomber))
            return "No ready fighter or torpedo bomber here";
        break;
    default:return "Use right-click to sail or fire";
    }
    return "";
}

string fleetSpecial(World& w,int from,int to,int kind){
    if(auto why=fleetSpecialCheck(w,from,to,kind);!why.empty())return why;
    auto& a=w.tiles[from];auto& b=w.tiles[to];
    string event;
    switch(a.vessel){
    case Transport:event=transferPassengers(w,a,to,kind);break;
    case Privateer:
        b.raid=1;
        hostilities(w,w.active,b.owner);
        event=b.road()?"Coastal road cut for one turn":"Fishery raided for one turn";
        notify(w,b.owner,event+" at hex "+to_string(w.hexNumber(to))+".");break;
    case Tender:++b.hull;event="Repaired one hull point";break;
    case Destroyer:b.mine=b.mineParent=-1;event="Mine swept";break;
    case Submarine:a.submerged=true;event="Submerged. Nearby ships can still detect you";break;
    case Minelayer:b.mine=w.active;b.mineParent=from;event="Sea mine laid";break;
    case Carrier:
        while(a.deckFighters+a.deckTorpedoes<2){
            if(aircraft(b,TorpedoBomber)>flown(b,TorpedoBomber)&&
               (!a.deckTorpedoes||aircraft(b,Fighters)<=flown(b,Fighters))){
                --b.planes[TorpedoBomber-Spotter];++a.deckTorpedoes;++a.usedDeckTorpedoes;
            }else if(aircraft(b,Fighters)>flown(b,Fighters)){
                --b.fighters;++a.deckFighters;++a.usedDeckFighters;
            }else break;
        }
        event="Deck loaded. "+to_string(a.deckFighters)+" fighters, "+to_string(a.deckTorpedoes)+" torpedo bombers";break;
    }
    a.sailed=true;
    notify(w,w.active,event+" at hex "+to_string(w.hexNumber(to))+".");
    sight(w);
    return "";
}
// Fleet decisions use the same sight, weapons, landing and support checks
// as the player. A destination may be a coast or a ship, not a movement order.
static int convoyKind(const Tile& beach){
    // Leave one city defender even when a transport could fit the whole army.
    if(!beach.pop||beach.army>3)return -1;
    if(beach.army<=1)return -2;
    if(deployable(beach,Marine)&&deployable(beach,Marine)<beach.army)return Marine;
    for(int k=0;k<Worker;++k)
        if(k!=Ram&&k!=Walker&&deployable(beach,k)&&deployable(beach,k)<beach.army)return k;
    return -2;
}
static int supportValue(const World& w,int from,int to,int& kind){
    auto& a=w.tiles[from];auto& b=w.tiles[to];
    kind=-1;
    if(a.vessel==Transport&&!count(a.cargo))kind=convoyKind(b);
    if(w.distance(from,to)==1){
        if(!fleetSpecialCheck(w,from,to,kind).empty())return 0;
    }else{
        // Evaluate a distant stop only as a plan, never as an executable order.
        switch(a.vessel){
        case Transport:{
            if(b.terrain==6||!amphibiousCheck(w,a,b,kind).empty())return 0;
            bool reachable=false;
            for(int j:w.nearTiles(to))if(visible(w,w.active,j)&&w.tiles[j].terrain==6)reachable=true;
            if(!reachable)return 0;
            break;
        }
        case Privateer:if(!navalEnemy(w,b.owner)||b.raid||b.army||
            (!b.road()&&b.improvement!=Fishery)||shipVisible(w,w.active,to))return 0;break;
        case Tender:if(!w.ally(w.active,b.ship)||b.vessel==Tender||b.hull>=hullMax(b.vessel))return 0;break;
        case Carrier:if(b.owner!=w.active||!b.has(Airbase)||b.damage||a.deckFighters+a.deckTorpedoes>0||
            (b.fighters<=b.fightersUsed&&aircraft(b,TorpedoBomber)<=flown(b,TorpedoBomber)))return 0;break;
        case Destroyer:if(!navalEnemy(w,b.mine))return 0;break;
        default:return 0;
        }
    }
    switch(a.vessel){
    case Transport:
        if(!count(a.cargo))return troops(b,Marine)?90:60;
        if(navalEnemy(w,b.owner))return 100;
        if(b.owner<0)for(int j:w.nearTiles(to))if(visible(w,w.active,j)&&navalEnemy(w,w.tiles[j].owner))return 65;
        return 0;
    case Tender:return 60+10*(hullMax(b.vessel)-b.hull);
    case Carrier:return 80;
    case Minelayer:return 40;
    case Destroyer:return 65;
    case Privateer:return 55;
    default:return 0;
    }
}
static int scoutValue(const World& w,int from,int dest){
    int score=0;
    for(int n:w.nearTiles(dest))if(w.inside(n)&&!(w.tiles[n].seen&(1<<w.active)))++score;
    return score?score*5+w.distance(from,dest):0;
}
void fleetAI(World& w){
    if(w.winner>=0)return;
    for(int i=0;i<w.endIndex();++i){
        auto& a=w.tiles[i];
        if(a.ship!=w.active||a.sailed||a.usedDeckFighters||a.usedDeckTorpedoes)continue;
        int shot=-1,priority=0,contact=-1,convoy=-1;
        int support=-1,rank=0,kind=-1;
        bool carrying=a.vessel==Transport&&count(a.cargo)>0;
        bool seeking=a.vessel==Transport||a.vessel==Tender||a.vessel==Carrier||
                     a.vessel==Minelayer||a.vessel==Destroyer||a.vessel==Privateer;
        for(int j=0;j<w.endIndex();++j){
            if(i==j||!visible(w,w.active,j))continue;
            const auto& t=w.tiles[j];
            int d=w.distance(i,j);
            bool seen=shipVisible(w,w.active,j);
            if(seen&&w.ally(w.active,t.ship)&&(t.vessel==Carrier||t.vessel==Transport)&&
               (convoy<0||d<w.distance(i,convoy)))convoy=j;
            if(seeking&&(d==1||a.vessel!=Minelayer)){
                int k=-1,score=supportValue(w,i,j,k)-d*3;
                if(score>rank){rank=score;kind=k;support=j;}
            }
            bool ship=seen&&navalEnemy(w,t.ship);
            if(!ship&&!(t.army>1&&navalEnemy(w,t.side())))continue;
            if(contact<0||d<w.distance(i,contact))contact=j;
            if(d>cannonReach(a.vessel,ship)||!sailCheck(w,i,j).empty())continue;
            int score=ship?95-5*t.hull+(t.vessel==Transport||t.vessel==Carrier?25:0):45;
            if(score>priority){shot=j;priority=score;}
        }
        if(shot>=0&&priority>=rank){sail(w,i,shot);continue;}
        if(support>=0&&w.distance(i,support)==1&&fleetSpecial(w,i,support,kind).empty())continue;
        if(shot>=0){sail(w,i,shot);continue;}
        if(a.vessel==Submarine&&!a.submerged&&contact>=0&&w.distance(i,contact)>2){
            fleetSpecial(w,i,i);continue;
        }
        if(a.vessel==Carrier&&contact>=0&&(a.deckFighters||a.deckTorpedoes)&&w.distance(i,contact)<=5)continue;
        // Escorts stay with vulnerable ships unless they must close to fire.
        int goal=support;
        if(goal<0&&(a.vessel==Cruiser||a.vessel==Destroyer||a.vessel==Frigate||a.vessel==Tender))goal=convoy;
        if(goal<0&&(!(a.vessel==Tender||a.vessel==Transport||a.vessel==Minelayer)||carrying))goal=contact;
        auto blocksPier=[&](int j){
            for(int h:w.nearTiles(j))if(w.tiles[h].owner==w.active&&w.tiles[h].has(Harbor))return true;
            return false;
        };
        bool clearPier=goal<0&&blocksPier(i)&&a.vessel!=Transport&&a.vessel!=Carrier;
        if(goal<0&&!clearPier&&a.vessel!=Galley&&a.vessel!=Privateer&&a.vessel!=Submarine&&!carrying)continue;
        const int reach=goal==contact&&goal>=0?
            (a.vessel==Carrier?5:max(1,cannonReach(a.vessel,w.tiles[goal].terrain==6))):1;
        auto value=[&](int j){
            if(goal<0)return scoutValue(w,i,j)+(clearPier&&!blocksPier(j)?12:0);
            int delta=w.distance(j,goal)-reach;
            return -std::abs(delta)*10-w.distance(i,j);
        };
        int dest=i,score=value(i);
        SeaRoute route(w,i);
        for(int j:route.water){
            if(navalEnemy(w,w.tiles[j].mine))continue;
            int candidate=value(j);
            if(candidate>score){score=candidate;dest=j;}
        }
        if(dest!=i)sail(w,i,dest);
    }
}
