// Aircraft stay at their home airfield or on deck. The strike preview and
// targeting AI use the same visible contacts. Reactions happen at resolution.
int flightRange(const Tile& base,int project){
    int radius=0;
    switch(project){
    case Fighters:radius=5;break;
    case Bombers:radius=7;break;
    case Airlift:radius=8;break;
    case Gunship:radius=4;break;
    case Spotter:case TorpedoBomber:case Electronic:case Interceptor:radius=6;break;
    default:return 0;
    }
    return radius+(base.has(AirCommand)?2:0);
}
static bool flightDeck(const Tile& t){return t.ship>=0&&t.vessel==Carrier;}
bool flightReady(const Tile& base,int project){
    if(!isAir(project))return false;
    if(flightDeck(base)){
        if(base.sailed)return false;
        return project==Fighters?base.usedDeckFighters<base.deckFighters:
            project==TorpedoBomber&&base.usedDeckTorpedoes<base.deckTorpedoes;
    }
    return base.pop&&!base.damage&&base.has(projectPrerequisite(project))&&flown(base,project)<aircraft(base,project);
}
static int airSide(const Tile& t){return flightDeck(t)?t.ship:t.pop?t.owner:-1;}
static void spendFlight(Tile& base,int project){
    if(flightDeck(base)){
        if(project==Fighters)++base.usedDeckFighters;
        else ++base.usedDeckTorpedoes;
    }else if(project==Fighters)++base.fightersUsed;
    else if(project==Bombers)++base.bombersUsed;
    else ++base.planesUsed[project-Spotter];
}
static int armorTarget(const Tile& t){
    for(int k:{Walker,Tank,Car})if(troops(t,k))return k;
    return -1;
}
static int strikeValue(const World& w,int i){
    if(!visible(w,w.active,i))return 0;
    const auto& t=w.tiles[i];
    if(t.terrain==6)return shipVisible(w,w.active,i)&&navalEnemy(w,t.ship)?(t.hull==1?4:2):0;
    return t.army>1&&navalEnemy(w,t.side())?(t.pop?2:1):0;
}
static Ranks passengers(const World& w,int from,int to){
    const auto& base=w.tiles[from];const auto& dest=w.tiles[to];
    Ranks sent{};
    int room=min(3,armyLimit(w,w.active)-dest.army);
    for(int k=0;k<Worker&&room>0;++k){
        if(dest.pop ? !footUnit(k) : k!=Airborne)continue;
        sent[k]=min(room,deployable(base,k));
        room-=sent[k];
    }
    return sent;
}
static string airliftCheck(const World& w,int from,int to){
    const auto& t=w.tiles[to];
    if(from==to)return "Choose another airstrip or drop zone";
    if(t.pop){
        if(t.owner!=w.active||!t.has(Airstrip)||t.damage)return "Choose your operational airstrip";
        if(t.army>=armyLimit(w,w.active))return "No room for arrivals";
    }else{
        if(w.distance(from,to)>4)return "Airborne drop range is 4 hexes";
        if(t.terrain==6||t.army||t.workers||t.settlers)return "Choose vacant land for an airborne drop";
        if(t.owner>=0&&t.owner!=w.active&&!navalEnemy(w,t.owner))return "Cannot drop across peaceful borders";
    }
    if(!count(passengers(w,from,to)))return t.pop?"No ready foot troops here":"Need ready airborne infantry";
    return "";
}
string flightCheck(const World& w,int from,int to,int project){
    if(w.winner>=0)return "Campaign complete";
    if(!w.inside(from)||airSide(w.tiles[from])!=w.active)return "Choose your airfield or carrier";
    if(!w.inside(to))return "Choose a hex on the map";
    const auto& base=w.tiles[from];
    const int range=flightRange(base,project);
    if(!range)return "Choose an aircraft";
    if(project==Interceptor)return "Interceptors patrol automatically";
    if(!flightReady(base,project))return base.damage?"Repair the airfield first":"No aircraft of this type ready";
    if(w.distance(from,to)>range)return "Flight range is "+to_string(range)+" hexes";
    if(project==Spotter)return "";
    if(!visible(w,w.active,to))return "Scout the target first";
    const auto& t=w.tiles[to];
    if(project==Airlift)return airliftCheck(w,from,to);
    if(project==Electronic){
        const bool aa=t.terrain==6?shipVisible(w,w.active,to)&&t.vessel==Cruiser&&navalEnemy(w,t.ship):
                                    troops(t,Flak)&&navalEnemy(w,t.side());
        if(!aa)return "Choose a hostile flak gun or AA cruiser";
        return t.jammed||t.aaSpent?"Air defense already suppressed or spent":"";
    }
    if(!strikeValue(w,to)){
        if(t.army==1&&navalEnemy(w,t.side()))return "Air strikes must leave one defender";
        return "Choose a ship or army belonging to a nation at war with you";
    }
    if(project==TorpedoBomber&&t.terrain!=6)return "Choose a detected hostile ship";
    if(project==Gunship&&armorTarget(t)<0)return "Choose an army with exposed armor";
    return "";
}

// An airlift can be intercepted over the corridor, not just on arrival.
// Use a deterministic shortest route that depends only on map geometry.
static std::vector<int> approach(const World& w,int from,int to,int project){
    std::vector<int> path{to};
    if(project!=Airlift)return path;
    while(w.distance(from,path.back())>1){
        const int prev=path.back();
        for(int j:w.nearTiles(prev))if(w.inside(j)&&w.distance(from,j)<w.distance(from,prev)){
            path.push_back(j);break;
        }
        if(prev==path.back())break;
    }
    return path;
}
enum class FlightResult { Arrive, Mitigated, TurnBack };
static FlightResult interceptFlight(World& w,int from,int to,int project){
    const auto path=approach(w,from,to,project);
    const bool seaAttack=w.tiles[to].terrain==6&&(project==Fighters||project==Bombers||project==TorpedoBomber);
    // At most one defense fires. Prefer full interception over mitigation.
    int chosen=-1,response=-1,strength=0;
    for(int i=0;i<w.endIndex();++i){
        const auto& guard=w.tiles[i];
        const int side=guard.ship>=0?guard.ship:guard.side();
        if(!navalEnemy(w,side))continue;
        auto covers=[&](int reach){
            for(int j:path)if(w.distance(i,j)<=reach)return true;
            return false;
        };
        if(flightReady(guard,Interceptor)&&covers(flightRange(guard,Interceptor))){
            chosen=i;response=Interceptor;break;
        }
        if(strength<3&&project!=Fighters&&!guard.intercepted&&flightReady(guard,Fighters)&&covers(3+guard.radarBoost)){
            chosen=i;response=Fighters;strength=3;
        }
        if(strength>=2||guard.jammed||guard.aaSpent||project==Electronic)continue;
        if(guard.ship>=0&&guard.vessel==Cruiser&&seaAttack&&covers(2)){
            chosen=i;response=Cruiser;strength=2;
        }else if(strength<1&&troops(guard,Flak)&&!seaAttack&&covers(1+guard.radarBoost)){
            chosen=i;response=MobileFlak;strength=1;
        }
    }
    if(chosen<0)return FlightResult::Arrive;
    auto& guard=w.tiles[chosen];
    if(response==Interceptor)spendFlight(guard,Interceptor);
    else if(response==Fighters)guard.intercepted=true;
    else guard.aaSpent=true;
    const string event=string(projects[response].name)+" intercepted "+projects[project].name+" near hex "+to_string(w.hexNumber(to))+".";
    notify(w,guard.ship>=0?guard.ship:guard.side(),event);
    notify(w,w.active,event);
    return response==MobileFlak&&project==Bombers?FlightResult::Mitigated:FlightResult::TurnBack;
}
static void hitArmor(Tile& t){
    const int k=armorTarget(t);
    --t.specialists[k-1];--t.army;
    // Reconcile graduates and movement as after any other casualty.
    retain(t,t.army);
}
static void strikeTargets(World& w,int to,int project,bool protectedCenter){
    int losses=0,hits=0,sunk=0;
    std::array<bool,Players> struck{};
    auto strike=[&](int i){
        if(!strikeValue(w,i))return;
        auto& t=w.tiles[i];
        int side=t.ship>=0?t.ship:t.side();
        if(!struck[side]){hostilities(w,w.active,side);struck[side]=true;}
        string result;
        if(t.ship>=0){
            int damage=min(t.hull,project==TorpedoBomber?2:1);
            hits+=damage;
            for(int n=0;n<damage;++n)result=hitShip(w,t);
            sunk+=t.ship<0;
        }else{
            ++losses;
            if(project==Gunship)hitArmor(t);
            else retain(t,t.army-1);
            if(t.ready>=0&&!troops(t,t.ready))t.ready=-1;
            result="One troop lost";
        }
        notify(w,side,result+" in air strike at hex "+to_string(w.hexNumber(i))+".");
    };
    if(!protectedCenter)strike(to);
    if(project==Bombers)for(int i:w.nearTiles(to))strike(i);
    if(!losses&&!hits)return;
    string report=string(projects[project].name)+" returned. Enemy losses";
    if(losses)report+="  /  "+to_string(losses)+(losses==1?" troop":" troops");
    if(hits)report+="  /  "+to_string(hits)+" hull";
    if(sunk)report+="  /  "+to_string(sunk)+(sunk==1?" ship sunk":" ships sunk");
    notify(w,w.active,report);
}
string fly(World& w,int from,int to,int project){
    auto why=flightCheck(w,from,to,project);
    if(!why.empty())return why;
    auto& base=w.tiles[from];auto& dest=w.tiles[to];
    spendFlight(base,project);
    const auto reaction=interceptFlight(w,from,to,project);
    if(reaction==FlightResult::TurnBack)return "";
    const string location=" at hex "+to_string(w.hexNumber(to))+".";
    if(project==Spotter){
        const int observers=mask(w,w.active);
        for(int i=0;i<w.endIndex();++i)if(w.inside(i)&&w.distance(to,i)<=2){
            w.tiles[i].surveyed|=observers;
            w.tiles[i].seen|=observers;
        }
        notify(w,w.active,"Survey until turn end"+location);
    }else if(project==Airlift){
        const auto group=passengers(w,from,to);
        if(dest.owner<0)dest.camp=w.active;
        else if(dest.owner!=w.active){
            hostilities(w,w.active,dest.owner);
            notify(w,dest.owner,"Hostile airborne landing"+location);
            take(w,to,w.active);
        }
        transferRanks(base,dest,group);
        notify(w,w.active,to_string(count(group))+" landed and spent their move"+location);
    }else if(project==Electronic){
        dest.jammed=true;
        int side=dest.ship>=0?dest.ship:dest.side();
        hostilities(w,w.active,side);
        notify(w,side,"Air defense suppressed for this turn"+location);
        notify(w,w.active,"Air defense suppressed for this turn"+location);
    }else strikeTargets(w,to,project,reaction==FlightResult::Mitigated);
    sight(w);
    return "";
}

// Recon aims at unobserved approaches, never at the contents of a fogged
// tile. Prefer extending coverage just beyond a known hostile border.
static int surveyValue(const World& w,int i){
    if(visible(w,w.active,i))return 0;
    int score=(w.tiles[i].seen&(1<<w.active))?1:5;
    for(int j:w.nearTiles(i))if(w.inside(j)){
        if(visible(w,w.active,j)){
            const auto& t=w.tiles[j];
            if(navalEnemy(w,t.side())||(shipVisible(w,w.active,j)&&navalEnemy(w,t.ship)))score+=8;
        }else score+=2;
    }
    return score;
}
static int airliftValue(const World& w,int from,int to){
    if(from==to)return 0;
    const auto& base=w.tiles[from];const auto& t=w.tiles[to];
    if((t.pop&&t.owner!=w.active)||(!t.pop&&!navalEnemy(w,t.owner)))return 0;
    if(!airliftCheck(w,from,to).empty())return 0;
    // Don't abandon the sending city, or shuttle between peaceful airbases.
    if(base.army<=count(passengers(w,from,to)))return 0;
    int value=0;
    for(int j:w.nearTiles(to))if(visible(w,w.active,j)){
        const auto& enemy=w.tiles[j];
        if(navalEnemy(w,enemy.side()))value+=t.pop?enemy.army:enemy.pop?6:0;
    }
    return value;
}
static int missionValue(const World& w,int from,int to,int project){
    if(project==Spotter)return surveyValue(w,to);
    if(!visible(w,w.active,to))return 0;
    if(project==Airlift)return airliftValue(w,from,to);
    const auto& target=w.tiles[to];
    if(project==Electronic){
        if(!flightCheck(w,from,to,project).empty())return 0;
        // Only spend the suppression sortie if a ready strike can follow.
        for(int i=0;i<w.endIndex();++i){
            const auto& base=w.tiles[i];
            if(airSide(base)!=w.active||w.distance(i,to)>9)continue;
            for(int p:{Bombers,Fighters,TorpedoBomber,Gunship})if(flightReady(base,p)){
                if(flightCheck(w,i,to,p).empty())return 4;
                for(int j:w.nearTiles(to))if(flightCheck(w,i,j,p).empty())return 2;
            }
        }
        return 0;
    }
    int value=strikeValue(w,to);
    if(!value)return 0;
    if(project==Gunship)return armorTarget(target)>=0?value+1:0;
    if(project==TorpedoBomber)return target.ship>=0?(target.hull==2?6:value):0;
    if(project==Bombers)for(int j:w.nearTiles(to))value+=strikeValue(w,j);
    return value;
}
void airAI(World& w){
    if(w.winner>=0)return;
    std::vector<int> bases;
    for(int i=0;i<w.endIndex();++i)if(airSide(w.tiles[i])==w.active&&
        (flightDeck(w.tiles[i])||w.tiles[i].has(Airstrip)))bases.push_back(i);
    // Scout and suppress first. Interceptors stay on automatic patrol.
    for(int project:{Spotter,Electronic,Airlift,TorpedoBomber,Gunship,Bombers,Fighters}){
        for(int from:bases){
            const auto& base=w.tiles[from];
            while(flightReady(base,project)){
                int best=-1,score=0;
                const int range=flightRange(base,project);
                for(int i=0;i<w.endIndex();++i){
                    if(!w.inside(i)||w.distance(from,i)>range)continue;
                    int value=missionValue(w,from,i,project);
                    if(value>score){score=value;best=i;}
                }
                if(best<0||!fly(w,from,best,project).empty())break;
            }
        }
    }
}
