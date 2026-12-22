// Included at the end of link.cpp. Uses the same private address policy,
// nonblocking sockets, invite generation and challenge proof as Fronts.
#include "partner.h"
namespace riven {
struct PartnerSocket {
    SOCKET server=INVALID_SOCKET,peer=INVALID_SOCKET;
    string rx,tx,token;
    bool connecting=false;
    float silence=0,interval=0,budget=10;
    int accepted=0;
    ~PartnerSocket(){closePort(peer);closePort(server);WSACleanup();}
    bool exchange(){
        if(connecting){
            fd_set w,err;FD_ZERO(&w);FD_SET(peer,&w);err=w;
            timeval wait{};
            int ready=select(0,nullptr,&w,&err,&wait);
            if(ready<0||FD_ISSET(peer,&err))return false;
            if(!ready)return true;
            connecting=false;
        }
        if(!tx.empty()){
            int n=::send(peer,tx.data(),int(tx.size()),0);
            if(n>0)tx.erase(0,n);
            else if(n==0||WSAGetLastError()!=WSAEWOULDBLOCK)return false;
        }
        char buf[16384];
        for(int pass=0;pass<16;++pass){
            int n=recv(peer,buf,sizeof(buf),0);
            if(n<=0)return n<0&&WSAGetLastError()==WSAEWOULDBLOCK;
            rx.append(buf,n);
            if(rx.size()>2097152)return false;
        }
        return true;
    }
};
vector<string> Partner::adapters(){
    WSADATA data;
    if(WSAStartup(MAKEWORD(2,2),&data))return {};
    auto addresses=addressesForHost();WSACleanup();
    return addresses;
}
void Partner::close(string why){
    joined=received=hosting=false;wire.reset();notice=std::move(why);
}
bool Partner::open(bool host,const string& requested,const string& key){
    close("Could not open private room.");
    WSADATA data;
    if(WSAStartup(MAKEWORD(2,2),&data))return false;
    auto socket=std::make_shared<PartnerSocket>();
    sockaddr_in dst{};
    if(!address(requested,dst))return false;
    dst.sin_port=htons(37432);
    auto& fd=host?socket->server:socket->peer;
    fd=::socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);
    if(fd==INVALID_SOCKET||!nonblocking(fd))return false;
    ip=requested;code=host?invite():key;
    if(code.size()!=8)return false;
    if(host){
        BOOL exclusive=TRUE;
        if(setsockopt(fd,SOL_SOCKET,SO_EXCLUSIVEADDRUSE,(char*)&exclusive,sizeof(exclusive))||
           bind(fd,reinterpret_cast<sockaddr*>(&dst),sizeof(dst))||listen(fd,1))return false;
    }else{
        socket->connecting=connect(fd,reinterpret_cast<sockaddr*>(&dst),sizeof(dst))!=0;
        if(socket->connecting&&WSAGetLastError()!=WSAEWOULDBLOCK)return false;
    }
    wire=socket;hosting=host;notice=host?"Waiting for teammate":"Connecting...";
    return true;
}

static string allyView(const Game& g,int accepted){
    std::ostringstream o;
    o<<"V "<<int(g.nav.id)<<' '<<g.nav.seed<<' '<<g.nav.colossal<<' '<<int(g.mode)<<' '<<g.lineup()
     <<' '<<g.ticks<<' '<<g.winner<<' '<<accepted<<' '<<g.team[0].metal<<' '<<g.team[0].freePower()
     <<' '<<g.beacons.size();
    for(auto& b:g.beacons)o<<' '<<b.p.x<<' '<<b.p.z<<' '<<b.owner;
    for(auto& u:g.all)if(u.active()&&(!u.side||g.seen(u,0)==2)){
        o<<' '<<u.id<<' '<<u.side<<' '<<int(u.k)<<' '<<u.p.x<<' '<<u.p.z<<' '<<u.face<<' '<<u.hp
         <<' '<<u.progress<<' '<<u.tier<<' '<<u.experimental<<' '<<u.moving<<' '<<u.fixed<<' '<<u.wet;
    }
    // The guest renders the host's lighting, public bridges, discovered
    // terrain scars and friendly fire. Keep hidden impacts off the wire.
    o<<" 0 "<<g.career.weatherMode()<<' '<<g.career.lightMode<<' '<<g.field.spans.size();
    for(auto& b:g.field.spans)o<<' '<<b.a.x<<' '<<b.a.z<<' '<<b.b.x<<' '<<b.b.z<<' '<<b.hp<<' '<<b.until;
    for(auto& scar:g.field.scars)if(g.cover[g.nav.cell(scar.p)].cleared)
        o<<" S "<<scar.p.x<<' '<<scar.p.z<<' '<<scar.radius;
    for(auto& f:g.field.flames)if(g.cover[f.cell].cleared)o<<" F "<<f.cell<<' '<<f.until;
    int shots=0;
    for(auto& f:g.fx)if(!f.side&&shots++<512)
        o<<" E "<<f.a.x<<' '<<f.a.z<<' '<<f.b.x<<' '<<f.b.z<<' '<<f.y1<<' '<<f.y2
         <<' '<<f.time<<' '<<f.ttl<<' '<<f.burst<<' '<<f.nuclear;
    o<<" X\n";
    return o.str();
}
static bool readAllyView(Game& g,std::istringstream& s,Partner& room){
    int map,seed,mode,lineup,tick,winner,count,power;
    float metal;
    bool big;
    if(!(s>>map>>seed>>big>>mode>>lineup>>tick>>winner>>room.lastOrder>>metal>>power>>count)||
       map<0||map>=mapCount||seed<0||seed>999999||mode<0||mode>int(MatchMode::Frontier)||
       lineup<0||lineup>6||count<1||count>maxOutposts||tick<0||tick>10000000||
       !std::isfinite(metal)||metal<0||metal>1.e8||abs(float(power))>1.e6||
       battlefields[map].frontier!=(mode==int(MatchMode::Frontier))||
       (lineup&&mode!=int(MatchMode::Frontier))||(lineup>3&&!big))return false;
    if(!room.received){
        g.nav.load(MapId(map),seed,big);g.lineup(lineup);
        g.reset(MatchMode(mode));g.all.clear();
    }else if(int(g.nav.id)!=map||g.nav.seed!=seed||g.nav.colossal!=big||g.lineup()!=lineup||
             int(g.mode)!=mode||tick<g.ticks)return false;
    if(winner< -1||winner>maxSides)return false;
    auto valid=[&](V p){return p.x>=0&&p.x<=g.nav.W&&p.z>=0&&p.z<=g.nav.H;};
    vector<Beacon> sites(count);
    for(auto& b:sites)if(!(s>>b.p.x>>b.p.z>>b.owner)||!valid(b.p)||b.owner< -1||b.owner>=g.players)return false;
    std::deque<Entity> army;
    int last=0,id;
    while(true){
        if(!(s>>id))return false;
        if(!id)break;
        int k;
        Entity e{};
        if(id<=last||id>100000000||army.size()>=32768||
           !(s>>e.side>>k>>e.p.x>>e.p.z>>e.face>>e.hp>>e.progress>>e.tier>>e.experimental>>e.moving>>e.fixed>>e.wet)||
           e.side<0||e.side>=g.players||k<0||k>=MeshCount||!(trainedUnit(Kind(k))||(k>=HQ&&k<=ShieldHub))||
           !valid(e.p)||!(e.hp>0&&e.hp<=1.e7f&&e.progress>=0&&e.progress<=1&&fabsf(e.face)<1.e6f)||
           e.tier<1||e.tier>3||(e.experimental&&k!=Factory&&k!=Tank&&k!=Arty))return false;
        e.id=last=id;e.k=Kind(k);e.sight=2;e.contacts[0]=2;
        army.push_back(std::move(e));
    }
    int sky,light,spans;
    if(!(s>>sky>>light>>spans)||sky<0||sky>cycling||light<0||light>cycling||
       spans<0||spans>FieldState::spanLimit)return false;
    FieldState terrain;
    terrain.spans.resize(spans);
    for(auto& b:terrain.spans)if(!(s>>b.a.x>>b.a.z>>b.b.x>>b.b.z>>b.hp>>b.until)||
        !valid(b.a)||!valid(b.b)||dist(b.a,b.b)<1||dist(b.a,b.b)>FieldState::spanLength||
        b.hp<0||b.hp>260||b.until<0)return false;
    vector<Effect> fx;
    for(;;){
        char tag;
        if(!(s>>tag))return false;
        if(tag=='X')break;
        if(tag=='S'){
            FieldState::Scar scar{};
            if(terrain.scars.size()>=FieldState::scarLimit||!(s>>scar.p.x>>scar.p.z>>scar.radius)||
               !valid(scar.p)||(scar.radius!=2.5f&&scar.radius!=nukeRadius))return false;
            terrain.scars.push_back(scar);
        }else if(tag=='F'){
            FieldState::Flame flame{};
            if(terrain.flames.size()>=FieldState::flameLimit||!(s>>flame.cell>>flame.until)||
               flame.cell<0||flame.cell>=g.nav.N||flame.until<tick||flame.until-tick>FieldState::burnTicks)return false;
            terrain.flames.push_back(flame);
        }else if(tag=='E'){
            Effect f{};
            if(fx.size()>=512||!(s>>f.a.x>>f.a.z>>f.b.x>>f.b.z>>f.y1>>f.y2>>f.time>>f.ttl>>f.burst>>f.nuclear)||
               !(fabsf(f.a.x)<4096&&fabsf(f.a.z)<4096&&fabsf(f.b.x)<4096&&fabsf(f.b.z)<4096&&
                 fabsf(f.y1)<4096&&fabsf(f.y2)<4096&&f.ttl>0&&f.ttl<3600&&f.time>=0&&f.time<=f.ttl))return false;
            fx.push_back(f);
        }else return false;
    }
    for(auto& scar:terrain.scars)g.cover[g.nav.cell(scar.p)].cleared=true;
    for(auto& f:terrain.flames)g.cover[f.cell].cleared=true;
    g.career.setClimate(sky,light);g.field=std::move(terrain);g.fx.swap(fx);
    g.all.swap(army);g.beacons.swap(sites);g.ticks=tick;g.time=tick*dt;g.winner=winner;
    g.team[0].metal=metal;g.team[0].cap=power;g.team[0].load=g.team[0].reserved=0;
    room.received=true;
    return true;
}
void Partner::send(const vector<int>& ids,int op,V p,int focus){
    if(!wire||hosting||!received||ids.empty()||wire->tx.size()>8192)return;
    std::ostringstream s;
    s<<"O "<<op<<' '<<p.x<<' '<<p.z<<' '<<focus;
    for(size_t i=0;i<ids.size()&&i<128;i++)s<<' '<<ids[i];
    wire->tx+=s.str()+" 0\n";
}
static bool allyOrder(Game& g,std::istringstream& s,int& accepted){
    int op,focus,id;V p;
    if(!(s>>op>>p.x>>p.z>>focus)||op<0||op>=100+MeshCount||!(p.x>=0&&p.x<=g.nav.W&&p.z>=0&&p.z<=g.nav.H))return false;
    vector<int> ids;
    while(true){
        if(!(s>>id))return false;
        if(!id)break;
        if(id<0||ids.size()>=128||std::find(ids.begin(),ids.end(),id)!=ids.end())return false;
        ids.push_back(id);
    }
    accepted=0;
    if(g.winner>=0)return true;
    auto* target=g.get(focus);
    if(focus&&(!target||(target->side&&g.seen(*target,0)!=2)))return true;
    for(int member:ids){
        auto* u=g.get(member);
        if(!u||u->side||!u->up()||u->carrier||u->reboot||u->disabledUntil>g.ticks)continue;
        if(op>=100){
            Kind k=Kind(op-100);
            if(!producer(u->k)||!trainedUnit(k))continue;
            bool offered=false;
            for(int i=0;i<slotsFor(u->k);++i)if(product(u->k,i)==k)offered=true;
            if(offered&&g.enqueue(*u,k).empty())++accepted;
        }else if(op>=10&&op<=10+ShieldHub-Mine){
            if(u->k==Engineer&&!u->partner&&g.place(*u,Kind(Mine+op-10),p,true,true,u->assist).empty()){
                ++accepted;break;
            }
        }else if(u->mobile()&&op<=2){
            if(op==2)accepted+=g.guardLine(*u,p,p,false);
            else accepted+=g.command(*u,p,false,focus,op==1);
        }
    }
    return true;
}
void Partner::pump(Game& g,float seconds){
    if(!wire)return;
    auto& w=*wire;
    if(w.peer==INVALID_SOCKET){
        sockaddr_in addr{};int len=sizeof(addr);
        SOCKET conn=accept(w.server,reinterpret_cast<sockaddr*>(&addr),&len);
        if(conn==INVALID_SOCKET)return;
        w.token=nonce();
        if(!privateNetwork(ntohl(addr.sin_addr.s_addr))||w.token.empty()||!nonblocking(conn)){closePort(conn);return;}
        w.peer=conn;w.tx="H "+build+" "+w.token+"\n";w.silence=0;
    }
    auto lost=[&](string reason){
        if(!hosting)close(reason);
        else{
            closePort(w.peer);w.rx.clear();w.tx.clear();w.token.clear();joined=false;
            notice=reason+" Rejoin with the same code.";
        }
    };
    w.interval-=seconds;w.silence+=seconds;w.budget=min(10.f,w.budget+seconds*8);
    if(w.silence>12||!w.exchange()||w.tx.size()>2097152)return lost("Connection lost.");
    size_t cut;
    while((cut=w.rx.find('\n'))!=string::npos){
        if(cut>(hosting?2048u:2097152u)||!cut)return lost("Invalid packet.");
        std::istringstream s(w.rx.substr(0,cut));w.rx.erase(0,cut+1);
        string tag;s>>tag;
        if(!joined){
            string value;
            if(hosting){
                auto expected=proof(code,w.token);
                if(tag!="J"||!(s>>value)||expected.empty()||expected!=value)return lost("Invite rejected.");
                joined=true;notice="Co-op connected";w.interval=0;
            }else{
                if(tag!="H"||!(s>>value>>w.token)||value!=build||w.token.size()!=32)return lost("Build mismatch.");
                w.tx="J "+proof(code,w.token)+"\n";joined=true;
            }
        }else if(tag=="V"&&!hosting){
            if(!readAllyView(g,s,*this))return lost("Invalid view.");
        }else if(tag=="O"&&hosting){
            if(w.budget<1||!allyOrder(g,s,w.accepted))return lost("Invalid order.");
            w.budget-=1;
            if(w.accepted)++issued;
        }else if(tag!="K"||!hosting)return lost("Unexpected packet.");
        s>>std::ws;if(!s.eof())return lost("Invalid packet.");
        w.silence=0;
    }
    if(joined&&w.interval<=0&&w.tx.empty()){
        w.tx=hosting?allyView(g,w.accepted):"K\n";w.interval=hosting?.125f:1.f;
    }
}
}
