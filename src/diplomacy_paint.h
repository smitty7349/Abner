// Included in Paint. Use public objectives and the agreed terms only.
void diplomacyDesk(){
    auto& v=a.v;auto& g=a.game;
    auto& d=a.diplomacy;auto& pact=g.pact;
    float x=(v.w-770)/2,y=(v.h-488)/2;
    box({0,0,v.w,v.h},deep,.7f);
    box({x-22,y-17,814,522},deep,.99f,7);
    outline({x-22,y-17,814,522},edge);
    text(x,y+17,"Diplomacy",26,white,3);
    text(x+166,y+18,"Battle paused     /     Tab cycles commanders",14,muted);
    if(g.teams)btn({x+491,y,157,35},DiplomacyAllies,"F    Allied orders");
    btn({x+657,y,113,35},DiplomacyClose,"Close    Esc");
    float width=min(200.f,778.f/(g.players-1)-8);
    for(int i=1;i<g.players;++i){
        float left=x+(i-1)*(width+8);
        btn({left,y+51,width,36},DiplomacySide+i,playerName(i),"",d.side==i);
        mark({left+16,y+69},5,teamColor(i));
    }
    const auto& plan=doctrines[int(commanderStrategy(g,d.side))];
    text(x,y+118,plan.name,21,teamColor(d.side),3,160);
    text(x+165,y+118,plan.summary,15,white,1,605);
    string status="No agreement";
    if(pact.active(g.ticks)){
        status="Ceasefire with "+playerName(pact.side)+"    /    "+duration(ceilf((pact.until-g.ticks)*dt))+" left";
        if(pact.sent())status+=pact.objective<0?"    /    Home reinforcement":"    /    Joint attack at "+string(1,char('A'+pact.objective));
    }else if(pact.side)status="Talks reopen in "+duration(ceilf((pact.until+Pact::cooldown-g.ticks)*dt));
    box({x,y+147,770,46},panel);
    text(x+13,y+170,status,16,pact.active(g.ticks)?green:muted,2,570);
    text(x+590,y+170,num(g.team[0].metal)+" metal available",14,gold,2,166,2);
    btn({x,y+212,185,38},DiplomacyProposal,"1    Ceasefire");
    text(x+201,y+231,"90 seconds of mutual protection. Scoring and vision stay separate.",15,white);
    btn({x,y+261,185,38},DiplomacyProposal+1,"2    Send 100 metal");
    text(x+201,y+280,"Transfer metal from your side to the selected ceasefire partner.",15,white);
    if(g.players>2){
        btn({x,y+310,185,38},DiplomacyProposal+2,"3    Reinforce home");
        text(x+201,y+329,"Request up to four units at your start. One mission per agreement.",15,white);
        btn({x,y+359,185,38},DiplomacyProposal+3,"4    Joint attack");
        btn({x+202,y+359,43,38},PrevPost,"<");
        int owner=g.beacons[d.post].owner;
        string post="Post "+string(1,char('A'+d.post))+"   /   "+(owner<0?string("Neutral"):playerName(owner));
        center({x+337,y+378},post,15,teamColor(owner),2,180);
        btn({x+429,y+359,43,38},NextPost,">");
        text(x+489,y+378,"Left / right    Choose a rival post",14,muted,1,281);
        text(x,y+419,"Select combat units before opening Diplomacy. Joint attack orders both groups to a third side's post.",14,muted,1,770);
    }else{
        line({x,y+321},{x+770,y+321},edge);
        text(x,y+356,"Reinforcements and joint attacks require a third side in Frontier.",16,ice,2);
        text(x,y+392,g.teams?"Use Allied orders to request support from your own team.":"Choose a three, four or eight side lineup to play with multiple rivals.",15,muted);
    }
    box({x,y+444,770,44},panel);
    text(x+13,y+466,d.feedback.empty()?"Agreements are optional. After each ceasefire, talks close for three minutes.":d.feedback,
        15,d.feedback.empty()?white:gold,2,744);
}
