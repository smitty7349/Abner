#include "engine.h"
#include <algorithm>
#ifndef __wasi__
#include <filesystem>
#include <random>
#endif

namespace mobile {
namespace {
using namespace empire;
using std::string;
using std::to_string;

string quotedText(const string& value){
    constexpr char digits[]="0123456789abcdef";
    string out="\"";
    for(unsigned char ch:value){
        if(ch<32){
            out+="\\u00";out+=digits[ch/16];out+=digits[ch%16];
        }else{
            if(ch=='"'||ch=='\\')out+='\\';
            out+=char(ch);
        }
    }
    return out+'"';
}
string boolean(bool value){return value?"true":"false";}
struct Array {
    string entries;
    void add(const string& json){
        if(!entries.empty())entries+=',';
        entries+=json;
    }
    string json()const{return "["+entries+"]";}
};
string error(const string& reason){return "{\"error\":"+quotedText(reason)+"}";}
string reply(const string& why,const string& message="",int focus=-1){
    if(!why.empty())return error(why);
    string text="{\"message\":"+quotedText(message);
    if(focus>=0)text+=",\"focus\":"+to_string(focus);
    return text+"}";
}
string confirm(const string& question){return "{\"confirm\":"+quotedText(question)+"}";}
string hexName(const World& w,int i){return "Hex "+to_string(w.hexNumber(i));}
string signedValue(int x){return (x>=0?"+":"")+to_string(x);}
string percentage(int x){return to_string(x)+"%";}
string readable(string msg){
    auto replace=[&](const string& from,const string& to){
        auto at=msg.find(from);
        if(at!=string::npos)msg.replace(at,from.size(),to);
    };
    // The shared engine journal includes Windows shortcuts.
    replace("Press D for relations.","Open Relations.");
    replace("Press F for city works.","Select the city for orders.");
    replace("Press E to choose a trait.","Choose a trait in Orders.");
    replace("Press V to check the requirements.","Check Paths to victory in Menu.");
    replace("Press D to respond.","Respond in Relations.");
    replace("Press D to","Open Relations to");
    replace("D negotiates passage.","Negotiate passage in Relations.");
    replace("passage (D).","passage.");
    replace("F6 to restore civilian jobs","Disable War mode for civilian jobs");
    replace("Q + ","Select ");
    replace("Shift+Q for","Forage for");
    return msg;
}
struct Menu {
    string title,detail,section;
    Array rows;
    Menu(string heading,string caption):title(std::move(heading)),detail(std::move(caption)){}
    void item(const string& label,const string& description,const string& op="",int a=0,int b=0,int c=0,int d=0,
              bool target=false,const string& blocked="",const string& question=""){
        string body=description;
        if(!blocked.empty())body+=(body.empty()?"":"  /  ")+blocked;
        string data="{\"label\":"+quotedText(label)+",\"detail\":"+quotedText(readable(body))+
            ",\"disabled\":"+boolean(op.empty()||!blocked.empty())+",\"op\":"+quotedText(op)+
            ",\"a\":"+to_string(a)+",\"b\":"+to_string(b)+",\"c\":"+to_string(c)+",\"d\":"+to_string(d)+
            ",\"e\":0,\"target\":"+boolean(target);
        if(!section.empty())data+=",\"section\":"+quotedText(section);
        if(!question.empty())data+=",\"confirm\":"+quotedText(question);
        rows.add(data+"}");
    }
    void order(const World& w,Action action,int i,const string& label,const string& hint,int j=0,const string& question=""){
        item(label,hint,"act",i,j,action,-1,false,check(w,action,i,j),question);
    }
    string json()const{
        return "{\"title\":"+quotedText(title)+",\"detail\":"+quotedText(detail)+",\"items\":"+rows.json()+"}";
    }
};
bool eliminated(const World& w){return !towns(w,w.first);}
bool finished(const World& w){return w.winner>=0||eliminated(w);}
string snapshot(const World& w,int s,bool room=false){
    const auto& civ=w.civ[s];
    auto net=income(w,s);
    string result;
    int winner=w.winner;
    if(winner==w.players)result="Draw at the round limit";
    else if(winner>=0)result=string(w.ally(winner,s)?"Victory":"Defeat")+"  /  "+nations[winner]+"  /  "+wins[w.ending];
    else if(!room&&eliminated(w)){
        winner=w.players;
        result="Defeat  /  You lost your last city.";
    }
    Array log,tiles;
    for(const auto& line:w.log[s])log.add(quotedText(readable(line)));
    for(int i=0;i<w.endIndex();++i)if(w.inside(i)){
        const auto& t=w.tiles[i];
        const bool live=visible(w,s,i);
        if(!live&&!(t.seen&(1<<s)))continue;
        string tile="{\"i\":"+to_string(i)+",\"terrain\":"+to_string(t.terrain)+",\"live\":"+boolean(live)+
            ",\"capital\":"+boolean(originalCapital(w,i));
        if(live){
            tile+=",\"owner\":"+to_string(t.owner)+",\"camp\":"+to_string(t.camp);
            if(t.resource)tile+=",\"resource\":"+to_string(t.resource);
            if(t.road())tile+=",\"road\":true";
            if(t.improvement)tile+=",\"improvement\":"+to_string(t.improvement);
            if(t.pop)tile+=",\"pop\":"+to_string(t.pop)+",\"name\":"+quotedText(cityName(t));
            if(t.army){
                int k=Infantry;
                for(int j=Scout;j<Worker;++j)if(troops(t,j)>troops(t,k))k=j;
                tile+=",\"army\":"+to_string(t.army)+",\"kind\":"+to_string(k);
            }
            if(t.workers)tile+=",\"workers\":"+to_string(t.workers);
            if(t.settlers)tile+=",\"settlers\":"+to_string(t.settlers);
            if(shipVisible(w,s,i))tile+=",\"ship\":"+to_string(t.ship)+",\"vessel\":"+to_string(t.vessel);
        }
        tiles.add(tile+"}");
    }
    string research=civ.research>=0?techs[civ.research].name:"None";
    return "{\"cols\":"+to_string(w.cols)+",\"rows\":"+to_string(w.rows)+",\"active\":"+to_string(room?w.active:s)+
        ",\"roundLimit\":"+to_string(w.roundLimit)+",\"difficulty\":"+to_string(w.difficulty)+
        ",\"eliminated\":"+boolean(!towns(w,s))+
        ",\"nation\":"+quotedText(nations[s])+",\"round\":"+to_string(w.round)+",\"ap\":"+to_string(w.active==s?w.ap:0)+
        ",\"money\":"+to_string(civ.money)+",\"ore\":"+to_string(civ.ore)+",\"culture\":"+to_string(civ.culture)+
        ",\"science\":"+to_string(net.science)+",\"income\":"+to_string(net.money)+",\"capital\":"+to_string(capital(w,s))+
        ",\"research\":"+quotedText(research)+",\"winner\":"+to_string(winner)+",\"result\":"+quotedText(result)+
        ",\"log\":"+log.json()+",\"tiles\":"+tiles.json()+"}";
}
string cityProgress(const World& w,const Tile& city){
    int project=activeProject(w,city);
    if(!project)return "Choose production";
    return string(projects[project].name)+"  "+to_string(activeWork(w,city))+"/"+to_string(workCost(w,project))+" work";
}
bool homeCity(const World& w,int i){return w.inside(i)&&w.tiles[i].owner==w.active&&w.tiles[i].pop;}
string production(const World& w,int i,bool trainingMenu){
    if(!homeCity(w,i))return error("Select your city.");
    const auto& t=w.tiles[i];
    Menu m(trainingMenu?"Train units":"Construction",cityName(t)+"  /  "+cityProgress(w,t)+"  /  "+to_string(queueSize(t))+" of 5 queued");
    for(int slot=0;slot<queueSize(t);++slot){
        string name=projects[queuedProject(t,slot)].name;
        m.item(to_string(slot+1)+". "+name,"Remove from queue","cancel",i,slot,0,0,false,"","Remove "+name+" from production?");
    }
    // Ready choices come first, with requirements on the remaining cards.
    for(int pass=0;pass<2;++pass)for(int p=1;p<Projects;++p){
        const int k=trainedKind(p);
        bool unit=k>=0||isShip(p)||isAir(p);
        if(trainingMenu!=unit||(!unit&&t.has(p)))continue;
        auto why=queueCheck(w,i,p);
        if(pass!=int(!why.empty()))continue;
        string label=projects[p].name;
        if(k>=0&&batch(w,w.active,k)>1)label+=" x"+to_string(batch(w,w.active,k));
        m.item(label,to_string(workCost(w,p))+" work  /  "+projects[p].effect,"enqueue",i,p,0,0,false,why);
    }
    return m.json();
}
string study(const World& w){
    const auto& n=w.civ[w.active];
    Menu m("Research",to_string(researchSize(n))+" of 5 queued  /  "+to_string(income(w,w.active).science)+" science each turn");
    for(int i=0;i<researchSize(n);++i){
        int k=queuedTech(n,i);
        string hint=i?"Queued":"Studied "+to_string(n.studied)+" / "+to_string(scienceCost(w,k));
        m.item(to_string(i+1)+". "+techs[k].name,hint+"  /  Tap to remove","cancelTech",i,0,0,0,false,"","Remove "+string(techs[k].name)+" from research?");
    }
    for(int pass=0;pass<2;++pass)for(int k=0;k<TechCount;++k){
        auto why=queueTechCheck(w,k);
        if(n.knows(k)||why=="Already queued"||pass!=int(!why.empty()))continue;
        m.item(techs[k].name,to_string(scienceCost(w,k))+" science  /  "+techs[k].effect,"tech",k,0,0,0,false,why);
    }
    return m.json();
}
void landOrders(Menu& m,const World& w,int i){
    const auto& t=w.tiles[i];
    m.section="Forces";
    if(t.army){
        string stats=to_string(t.army)+" troops  /  "+to_string(fieldAttack(w,t))+" attack  /  "+
            to_string(fieldDefense(w,t))+" defense  /  rank "+to_string(t.veteran);
        m.item("Move or attack",stats,"move",i,0,-1,0,true,deployable(t)?"":"No moves left");
        if(t.army>1)m.item("Detach one","Move a single soldier out of this stack","move",i,0,-1,1,true);
    }
    m.section="Civilians";
    if(t.settlers){
        m.item("Move settler","Find unclaimed land and buy or influence it","act",i,0,MoveSettler,-1,true);
        m.order(w,Settle,i,"Found city","Use one settler on your land, at least three hexes from any city");
    }
    if(t.workers){
        m.item("Move worker",to_string(buildsLeft(t))+" builds left","act",i,0,MoveWorker,-1,true);
        m.item("Pave route","Move and link owned hexes for 8 credits per new section","act",i,0,Pave,-1,true);
        m.item("Assist construction","Add 3 work to a building in this or an adjacent city","act",i,0,Assist,-1,true);
        for(int k=Crops;k<ImprovementCount;++k)
            m.item(workNames[k],string(benefits[k])+"  /  8 credits. Pick this or an adjacent hex.","improve",i,0,k,0,true);
    }
    if(t.workers||t.pop){
        int home=workerCity(w,i);
        if(home>=0)m.item(w.tiles[home].autoWorkers?"Pause workers":"Automate workers",
            cityName(w.tiles[home])+"  /  Improving the district at turn end","workers",i);
    }
    m.section="Forces";
    if(t.army){
        int mask=militaryMask(t,-1);
        m.item((t.fortified&mask)==mask?"Unfortify":"Fortify","Hold and defend this position","fortify",i);
        m.item((t.exploring&mask)==mask?"Stop exploring":"Auto explore","Search uncharted areas without attacking","explore",i,0,-1);
        m.item("Hold this turn","Skip ready troops until next turn","hold",i);
        if(choicesLeft(t))for(int bit:{Vanguard,Bulwark,Medics})if(!(t.traits&bit))
            m.item(bit==Vanguard?"Vanguard":bit==Bulwark?"Bulwark":"Medics",bit==Vanguard?"Attack bonus":bit==Bulwark?"Defense bonus":"Heal after battle","promote",i,bit);
        for(int k=0;k<Worker;++k)if(int n=troops(t,k)){
            string label=to_string(n)+" "+(n==1?singleNames[k]:unitNames[k]);
            bool available=deployable(t,k)>0;
            string help=skillHelp[k];
            if(n!=t.army)m.item("Move "+label,passiveSkill(k)?help:"Move or attack with this type only","move",i,0,k,0,true,available?"":"Already moved");
            if(k==Scout&&n<t.army)m.item(t.exploring&(1<<k)?"Stop scouts":"Explore with scouts","Leave the other troops here","explore",i,0,k);
            if(passiveSkill(k))continue;
            m.item(label+"  /  "+skills[k],help,"act",i,i,Special,k,targetedSkill(k),available?"":"Already moved");
            if(k==Ranger)m.item("Forage","+2 food per archer on grass, forest or coast","act",i,i,Special,k,false,check(w,Special,i,i,k));
        }
    }
    if(t.owner==w.active)m.order(w,Rally,i,"Rally reserves","Bring troops here from neighboring stacks, leaving a guard in each");
}
void cityOrders(Menu& m,const World& w,int i){
    const auto& t=w.tiles[i];
    m.item("Construction",cityProgress(w,t),"@build",i);
    m.item("Train units","Land, sea and air  /  "+to_string(queueSize(t))+" of 5 queued","@train",i);
    if(t.damage)m.order(w,Repair,i,"Repair","Restore city operations for 12 credits");
    if(activeProject(w,t))m.order(w,Rush,i,"Rush production",to_string(price(w,t))+" credits");
    m.item(t.governor?"Disable governor":"Enable governor","The governor chooses a building when your queue is empty","governor",i);
    m.order(w,Festival,i,"Festival","Spend 16 credits for 25 loyalty");
    m.order(w,Muster,i,"Muster infantry","Spend 24 credits and 3 ore");
    if(t.has(Temple))m.item("Convert territory","Influence a nearby rival tile for 10 culture","act",i,0,Convert,-1,true);
    if(towns(w,w.active)>1)m.item("Send food","Transfer 5 food to a connected city","act",i,0,SendFood,-1,true);
    const char* jobs[]={"Balanced","Farmers","Engineers","Scholars","Artists"};
    if(!inWarMode(w,t))for(int j=0;j<5;++j)m.order(w,Workforce,i,string("Jobs  /  ")+jobs[j],"Assign city workforce",j);
}
void waterAndAir(Menu& m,const World& w,int i){
    const auto& t=w.tiles[i];
    if(t.ship==w.active){
        int v=t.vessel;
        m.item(string(projects[v].name)+"  /  Sail or fire",to_string(t.hull)+" hull  /  "+fleetHint(t),"sail",i,0,0,0,true,t.sailed?"Ship already acted":"");
        if(v==Transport||v==Privateer||v==Tender||v==Destroyer||v==Submarine||v==Carrier||v==Minelayer)
            m.item("Fleet action",fleetHint(t),"fleet",i,i,-1,0,v!=Submarine);
    }
    if(!homeCity(w,i)&&!(t.ship==w.active&&t.vessel==Carrier))return;
    for(int p=Fighters;p<Projects;++p)if(isAir(p)){
        int count=t.ship==w.active?(p==Fighters?t.deckFighters:p==TorpedoBomber?t.deckTorpedoes:0):aircraft(t,p);
        if(count)m.item("Fly "+string(projects[p].name),"Range "+to_string(flightRange(t,p))+"  /  "+projects[p].effect,
            "fly",i,0,p,0,true,p==Interceptor?"Automatic patrol":flightReady(t,p)?"":"No flights ready");
    }
}
string inspect(const World& w,int i){
    const auto& t=w.tiles[i];
    bool live=visible(w,w.active,i);
    if(!live&&!(t.seen&(1<<w.active)))return error("Explore this area first.");
    string title=live&&t.pop?cityName(t):terrainNames[t.terrain];
    string detail=hexName(w,i);
    if(live){
        if(t.side()>=0)detail+="  /  "+string(nations[t.side()]);
        if(t.resource)detail+="  /  "+string(resourceNames[t.resource]);
        if(t.improvement)detail+="  /  "+string(workNames[t.improvement]);
        if(t.pop)detail+="  /  Population "+to_string(t.pop)+"  /  Loyalty "+to_string(t.loyalty);
        if(t.side()!=w.active&&t.army)detail+="  /  "+to_string(t.army)+" troops";
        if(shipVisible(w,w.active,i))detail+="  /  "+string(nations[t.ship])+" "+projects[t.vessel].name;
    }else detail+="  /  Outside current sight";
    Menu m(title,detail);
    if(live){
        if(t.owner<0){
            m.order(w,BuyLand,i,"Buy land","Claim this tile for 12 credits");
            m.order(w,InfluenceLand,i,"Influence","Claim this tile for 10 culture");
        }
        m.section="City";
        if(homeCity(w,i))cityOrders(m,w,i);
        m.section="Forces";
        waterAndAir(m,w,i);
        if(t.side()==w.active)landOrders(m,w,i);
    }
    m.section.clear();
    m.order(w,Survey,i,"Survey","Spend 8 credits to reveal a radius of three until turn end");
    return m.json();
}
string roster(const World& w,bool cities){
    Menu m(cities?"Cities":"Forces",cities?"Select a city to manage its production":"Select a formation to issue orders");
    if(cities)m.item(allWorkersAuto(w,w.active)?"Pause all workers":"Automate all workers","Apply across your cities","allWorkers");
    for(int i=0;i<w.endIndex();++i){
        const auto& t=w.tiles[i];
        if(cities){
            if(homeCity(w,i))m.item(cityName(t),cityProgress(w,t),"@inspect",i);
        }else{
            if(t.ship==w.active)m.item(projects[t.vessel].name,hexName(w,i)+(t.sailed?"  /  Moved":"  /  Ready"),"@focus",i);
            if(t.side()==w.active&&(t.army||t.workers||t.settlers)){
                string title=t.pop?cityName(t):hexName(w,i);
                m.item(title,to_string(readyCount(t))+" ready of "+to_string(t.army)+" troops  /  "+to_string(t.workers)+" workers  /  "+
                       to_string(t.settlers)+" settlers","@focus",i);
            }
        }
    }
    return m.json();
}
string diplomacy(const World& w){
    const int s=w.active;
    Menu m("Relations","Meet other nations by exploring. Contact persists even when their units move out of sight.");
    int unknown=0;
    for(int i=0;i<w.players;++i){
        if(i==s)continue;
        if(!w.met(s,i)){++unknown;continue;}
        const auto& p=w.links[s][i];const int offer=w.links[i][s].offer;
        string name=nations[i];
        if(!towns(w,i)){m.item(name,"Defeated");continue;}
        string status=w.ally(s,i)?"Permanent ally":p.war?"At war":p.peace?"Peace pact  /  "+to_string(p.peace)+" turns":"At peace";
        m.item(name,status+"  /  Opinion "+signedValue(p.opinion)+"  /  Trade "+to_string(p.trade)+"  /  Open borders "+to_string(p.open));
        if(!w.ally(s,i)){
            if(offer)m.order(w,DeclineOffer,i,"Decline proposal","Reject the pending offer");
            m.order(w,Trade,i,offer==1?"Accept trade":"Trade route","Trade for ten rounds and exchange capital locations");
            m.order(w,OpenBorders,i,offer==3?"Accept passage":"Trade and open borders","Ten rounds of reciprocal passage");
            m.order(w,Peace,i,offer==2?"Accept peace":p.war?"Negotiate truce":"Peace pact","Eight rounds of peace");
            m.order(w,Sanction,i,"Embargo","Break trade and worsen relations");
            m.order(w,Spy,i,"Spy","45 credits for four rounds of intelligence");
            m.order(w,Sabotage,i,"Sabotage","55 credits to disrupt production");
            if(!p.war)m.order(w,DeclareWar,i,"Declare war","End agreements with "+name,0,"Declare war on "+name+"?");
        }
        m.order(w,Aid,i,"Send aid to "+name,"Spend 35 credits to improve relations");
    }
    if(unknown)m.item("Undiscovered",to_string(unknown)+" nations remain beyond your sight.");
    return m.json();
}
string policy(const World& w){
    Menu m("Domestic policy","Each change of government, beliefs or taxes uses one civic order.");
    const auto& n=w.civ[w.active];
    m.item(n.mobilized?"Restore civilian production":"Mobilize all cities",
        "War mode trains land troops automatically and preserves civilian queues.","mobilize");
    constexpr const char* taxes[]={"Low","Standard","High"};
    constexpr const char* benefit[]={"No modifier","+2 work per city","+2 culture per city","Army bonus, -2 loyalty",
        "No belief","+2 food per city","+2 science per city","+2 credits per city",
        "Lowest income, +3 loyalty","Balanced, +1 loyalty","Most income, -1 loyalty"};
    for(int i=0;i<4;++i)m.order(w,Government,i,string("Government  /  ")+governments[i],benefit[i]);
    for(int i=0;i<4;++i)m.order(w,Belief,i,string("Beliefs  /  ")+beliefs[i],benefit[i+4]);
    for(int i=0;i<3;++i)m.order(w,Taxes,i,string("Taxes  /  ")+taxes[i],benefit[i+8]);
    return m.json();
}
string victoryMenu(const World& w){
    Menu m("Paths to victory","Achieve one outcome by the end of round "+to_string(w.roundLimit)+". Otherwise the campaign ends in a draw.");
    string goalText[]={
        "Hold all "+to_string(w.players)+" original capitals.",
        "For three turns, sustain "+to_string(prosperityCities(w))+" thriving cities and "+to_string(prosperityIncome(w))+" net credits per turn.",
        "For three turns, hold "+to_string(influenceTarget(w))+" influenced tiles and earn "+to_string(influenceRate(w))+" culture per turn.",
        "Reach "+to_string(concordTarget(w))+" turns at peace with trade, open borders and peace pacts. Lead at least one pact.",
        "Launch a colony ship and guide it to settlement from your original capital."};
    int index=0;
    for(int p:victoryPaths)m.item(string(wins[p])+"  /  "+percentage(goal(w,w.active,p)),goalText[index++]);
    for(int i=0;i<w.players;++i)if(w.met(w.active,i)){
        int known=0;
        for(int k=0;k<TechCount;++k)known+=w.civ[i].knows(k);
        int best=leadingGoal(w,i);
        m.item(nations[i],to_string(known)+" technologies  /  "+(best<0?string("Defeated"):string(wins[best])+" "+percentage(goal(w,i,best))));
    }
    return m.json();
}
string move(World& w,int from,int to,int kind,bool one,int decision){
    if(!w.inside(to)||!visible(w,w.active,to)||kind< -1||kind>=Worker)return error("Choose a visible target.");
    const auto& t=w.tiles[to];
    bool attack=t.side()!=w.active&&!t.openLand();
    Action action=attack?(one?AssaultOne:Assault):(one?MarchOne:March);
    auto why=check(w,action,from,to,kind);
    if(!why.empty())return error(readable(why));
    if(attack&&!decision){
        string text="Attack "+(t.pop?cityName(t):hexName(w,to))+"? ";
        if(t.side()>=0&&!w.links[w.active][t.side()].war)text+="This declares war on "+string(nations[t.side()])+". ";
        if(wallHolds(t))text+="The walls absorb this attack.";
        else if(!t.army)text+="The tile is undefended.";
        else {
            auto f=forecast(w,from,to,kind,false,one);
            text+=percentage(f.odds)+" chance with auto-resolve.";
            if(t.terrain<6&&f.attack>0&&f.defense>0){
                return "{\"confirm\":"+quotedText(text)+",\"mission\":["+to_string(1+w.rng%999999)+","+
                    to_string(t.terrain)+","+to_string(f.attack)+","+to_string(f.defense)+","+
                    to_string(w.civ[w.active].era)+"]}";
            }
        }
        return confirm(text);
    }
    // A completed field command carries survivors and damage in two 7-bit slots.
    // Recheck the campaign order so stale missions cannot move a spent column.
    if(decision>1){
        const int survived=(decision>>7)&127,damage=decision&127;
        if(!attack||!t.army||wallHolds(t)||t.terrain>=6||(decision>>15)!=1||
           survived<35||survived>100||damage>65)return error("Invalid field result.");
        battleResult(w,forecast(w,from,to,kind,false,one),(decision&(1<<14))!=0,survived,damage);
    } else why=act(w,action,from,to,kind);
    const auto& history=w.log[w.active];
    string summary="Moved";
    if(attack&&!history.empty()){
        auto split=history.front().find("   ");
        summary=readable(history.front().substr(split==string::npos?0:split+3));
    }
    return reply(why,summary,t.side()==w.active?to:from);
}
string order(World& w,int i,int j,int code,int kind,bool accepted){
    // Accept only commands exposed in menus. Check every index before
    // converting integer messages or passing them to the rules engine.
    switch(code){
    case Government:case Belief:case Taxes:
        if(i<0||i>(code==Taxes?2:3))return error("Invalid policy");
        break;
    case Trade:case Peace:case OpenBorders:case Sanction:case Spy:case Sabotage:case Aid:case DeclineOffer:case DeclareWar:
        if(i<0||i>=w.players||!w.met(w.active,i))return error("Meet this nation first");
        break;
    case Settle:case Muster:case Festival:case Rally:case Survey:case Rush:case Repair:
    case BuyLand:case InfluenceLand:case Workforce:case MoveWorker:case Pave:case MoveSettler:
    case Special:case Assist:case Convert:case SendFood:
        if(!w.inside(i))return error("Choose a tile");
        if(code==Special&&(kind<0||kind>=Worker))return error("Choose a military type");
        if((code==Special||code==MoveWorker||code==MoveSettler||code==Pave||code==Assist||code==Convert||code==SendFood)&&
            !visible(w,w.active,j))return error("Choose a visible tile");
        break;
    default:return error("Invalid order");
    }
    auto action=static_cast<Action>(code);
    if(auto why=check(w,action,i,j,kind);!why.empty())return error(readable(why));
    if(!accepted&&action==Special&&(kind==Gun||kind==Rocket||(kind==Ranger&&i!=j)))
        return confirm("Fire on "+hexName(w,j)+"?");
    auto why=act(w,action,i,j,kind);
    return reply(readable(why),"Order complete",action==MoveWorker||action==MoveSettler||action==Pave?j:-1);
}
string nextTurn(World& w){
    const int s=w.first;
    int before=w.contacts[s];
    advance(w);
    while(!finished(w)&&w.active!=s){
        computer(w);
        if(w.winner<0)advance(w);
    }
    string met;
    for(int i=0;i<w.players;++i)if((w.contacts[s]&~before)&(1<<i)){
        if(!met.empty())met+=", ";
        met+=nations[i];
    }
    return reply("",finished(w)?"Campaign complete":met.empty()?"Round "+to_string(w.round):"First contact with "+met);
}
} // namespace

std::string Engine::viewFor(int seat) const {
    if(!ready||seat<0||seat>=world.humans)return error("Unknown player.");
    return snapshot(world,seat,true);
}

std::string Engine::request(const std::string& op,int a,int b,int c,int d,int e,const std::string& file){
    auto& w=world;
#ifndef __wasi__
    if(op=="new"){
        if(a<0||a>=MapSizes||b<0||b>2||c<2||c>4||d<0||d>2)return error("Invalid campaign settings");
        std::mt19937 rng(std::random_device{}());
        World next;
        start(next,std::uniform_int_distribution<int>(1,9999999)(rng),b,c,1,e!=0,d,a,true);
        next.first=next.active=std::uniform_int_distribution<int>(0,next.players-1)(rng);
        if(!file.empty()&&!save(next,std::filesystem::u8path(file).wstring()))return error("Cannot create campaign save.");
        w=std::move(next);ready=true;
        return reply("","Campaign founded",capital(w,w.first));
    }
    if(op=="resume"){
        World next;
        if(file.empty()||!load(next,std::filesystem::u8path(file).wstring())||next.humans!=1||(!finished(next)&&next.active!=next.first))
            return error("Cannot restore this campaign.");
        w=std::move(next);ready=true;
        return reply("","Campaign resumed",capital(w,w.first));
    }
#endif
    if(!ready)return error("Start a campaign first.");
    if(op=="state")return snapshot(w,w.first);
#ifndef __wasi__
    if(op=="save"){
        if(file.empty()||!save(w,std::filesystem::u8path(file).wstring()))return error("Cannot save this campaign.");
        return reply("","Saved");
    }
#endif
    if(op=="victory")return victoryMenu(w);
    if(w.winner>=0||!towns(w,w.active))return error("Campaign complete");
    if(op=="end")return nextTurn(w);
    if(op=="diplomacy")return diplomacy(w);
    if(op=="policy")return policy(w);
    if(op=="study")return study(w);
    if(op=="cities"||op=="units")return roster(w,op=="cities");
    if(op=="tech")return reply(enqueueTech(w,a),"Research queued");
    if(op=="cancelTech"&&a>=0&&a<5)return reply(cancelTech(w,a),"Research updated");
    if(op=="mobilize"){toggleWarMode(w);return reply("","Production updated");}
    if(op=="allWorkers")return reply(toggleAllWorkers(w),"Worker orders updated");
    if(op=="act")return order(w,a,b,c,d,e!=0);
    if(!w.inside(a))return error("Choose a tile.");
    if(op=="inspect")return inspect(w,a);
    if(op=="build"||op=="train")return production(w,a,op=="train");
    if(op=="enqueue"&&b>Idle&&b<Projects)return reply(enqueue(w,a,b),"Production queued");
    if(op=="cancel"&&b>=0&&b<5)return reply(cancelProject(w,a,b),"Production updated");
    if(op=="governor"&&homeCity(w,a)){w.tiles[a].governor=!w.tiles[a].governor;return reply("","Governor updated");}
    if(op=="workers")return reply(toggleWorkers(w,a),"Worker orders updated");
    if(op=="move")return move(w,a,b,c,d!=0,e);
    if(op=="hold"&&holdPosition(w,a))return reply("","Hold updated");
    if(op=="fortify"&&fortifyGroup(w,a,-1))return reply("","Fortification updated");
    if(op=="explore"&&c>=-1&&c<Worker){
        auto result=toggleExplore(w,a,c);
        return reply("",readable(result.message),result.destination);
    }
    if(op=="promote"&&(b==Vanguard||b==Bulwark||b==Medics))return reply(promote(w,a,b),"New trait acquired");
    if(!w.inside(b))return error("Choose a target.");
    if(op=="improve"&&c>=Crops&&c<ImprovementCount)return reply(act(w,Improve,a,c,b),"Improvement built");
    if(op=="sail"){
        auto why=sailCheck(w,a,b);
        if(!why.empty())return error(readable(why));
        if(!e&&(shipVisible(w,w.active,b)||w.tiles[b].terrain!=6))return confirm("Fire on "+hexName(w,b)+"?");
        why=sail(w,a,b);
        return reply(why,"Fleet order complete",w.tiles[b].ship==w.active?b:a);
    }
    if(op=="fleet")return reply(fleetSpecial(w,a,b),"Fleet order complete");
    if(op=="fly"&&c>=0&&c<Projects&&isAir(c)){
        if(auto why=flightCheck(w,a,b,c);!why.empty())return error(why);
        if(!e&&c!=Spotter&&c!=Airlift)return confirm("Launch aircraft against "+hexName(w,b)+"?");
        return reply(fly(w,a,b,c),"Flight complete");
    }
    return error("Order unavailable");
}
} // namespace mobile
