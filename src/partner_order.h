// Local duel commands and remote requests share the same host-side checks.
// The trusted seat comes from the connection, never the order payload.
struct PartnerRequest {
    int op=0,focus=0;
    V p{};
    vector<int> ids;
    bool valid(const Game& g)const{
        if(ids.empty()||ids.size()>128||focus<0||focus>100000000||op<0||
           !(op<=partnerFollow||(op>=10&&op<=10+ShieldHub-Mine)||
             (op>=100&&op<100+MeshCount)||(op>=200&&op<200+MeshCount))||
           !(p.x>=0&&p.x<=g.nav.W&&p.z>=0&&p.z<=g.nav.H))return false;
        for(auto i=ids.begin();i!=ids.end();++i)
            if(*i<=0||*i>100000000||std::find(ids.begin(),i,*i)!=i)return false;
        return true;
    }
    bool parse(std::istringstream& s,const Game& g){
        if(!(s>>op>>p.x>>p.z>>focus))return false;
        int id;
        while(s>>id){
            if(!id){s>>std::ws;return s.eof()&&valid(g);}
            if(ids.size()>=128)return false;
            ids.push_back(id);
        }
        return false;
    }
};
struct PartnerReply {
    int accepted=0;
    string feedback;
};
static string partnerAction(Game& g,Entity& u,const PartnerRequest& o,Entity* target,int beacon,bool duel){
    if(!u.up()||u.reboot||u.disabledUntil>g.ticks)return "Unit not ready";
    if(o.op>=100){
        const bool loaded=o.op>=200;
        Kind k=Kind(o.op-(loaded?200:100));
        if(!producer(u.k)||!trainedUnit(k))return "Choose a producer";
        return g.enqueue(u,k,false,loaded);
    }
    if(o.op>=10){
        Kind k=Kind(Mine+o.op-10);
        if(u.partner||!(u.builds()||(u.fixed&&k==Power)))return "Select an engineer";
        V p=o.p;
        auto result=g.place(u,k,p,true,true,!duel&&u.k==Engineer&&u.assist);
        return result=="Site occupied"?"Choose another site":result;
    }
    if(o.op==5){
        if(!producer(u.k)||u.queue.empty())return "No production to cancel";
        g.cancel(u);
        return "";
    }
    if(o.op==4){
        if(u.upgradePending){u.upgradePending=false;return "";}
        return g.upgrade(u);
    }
    if(o.op==3){
        if(u.k==Engineer&&!u.orders.empty()&&u.orders.front().construction)u.assist=false;
        if(transport(u.k)&&u.loading)g.cancelLift(u);
        if(u.boarding()){
            auto* ferry=g.get(u.orders.front().focus);
            if(ferry&&g.cargoCount(*ferry,true)==1)g.cancelLift(*ferry);
        }
        u.wave=0;u.orders.clear();u.rally.clear();u.finishedTick=-1;
        return "";
    }
    if(o.op==2)return g.guardLine(u,o.p,o.p,false)?"":"Cannot hold there";
    if(!o.op&&target&&target->side==u.side&&transport(target->k)&&passengerKind(u.k))
        return g.board(u,*target);
    if(!o.op&&transport(u.k)&&u.loading)return g.deliver(u,o.p,beacon);
    if(!u.mobile()&&!producer(u.k)&&!target)return "Select a mobile unit";
    if(g.command(u,o.p,false,o.focus,o.op==1,beacon))return "";
    return target?"Cannot engage that target":"No route to that position";
}
static PartnerReply partnerApply(Game& g,const PartnerRequest& o,const Partner& room,int seat){
    if(seat<0||seat>=g.players)return {0,"Observer only"};
    if(!room.live())return {0,"Waiting for commanders"};
    if(g.winner>=0)return {0,"Battle complete"};
    if(o.op==partnerFollow){
        const auto result=g.followGroup(seat,o.focus,o.ids);
        if(!result.added)return {0,result.error};
        return {result.added,std::to_string(result.added)+" following "+g.get(o.focus)->title()};
    }
    Entity* target=g.get(o.focus);
    if(o.focus&&(!target||!target->active()||(target->side!=seat&&g.seen(*target,seat)!=2)))
        return {0,"No identified target"};
    int beacon=-1;
    if(!o.op&&!target)for(int i=0;i<int(g.beacons.size());++i)
        if(dist(o.p,g.beacons[i].p)<=Beacon::radius){beacon=i;break;}
    PartnerReply reply;
    for(int id:o.ids){
        auto* u=g.get(id);
        if(!u||u->side!=seat||!u->active())continue;
        string why=partnerAction(g,*u,o,target,beacon,room.duel);
        if(!why.empty()){if(reply.feedback.empty())reply.feedback=why;continue;}
        if(room.duel)takeCommand(g,*u);
        ++reply.accepted;
        if(o.op>=10&&o.op<100)break; // One footprint per requested site.
    }
    if(!reply.accepted&&reply.feedback.empty())reply.feedback="No available units selected";
    return reply;
}
