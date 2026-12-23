// Included at the end of link.cpp. Uses the same private address policy,
// nonblocking sockets, invite generation and challenge proof as Fronts.
#include "partner.h"
#include <iomanip>
#include <unordered_map>
namespace riven {
#include "partner_order.h"

// One stream per remote endpoint. No shared input, feedback or send backlog.
struct PartnerSocket {
    SOCKET peer=INVALID_SOCKET;
    string rx,tx,token;
    bool connecting=false;
    int index=0; // Unassigned until the host recognizes this connection's proof.
    float silence=0,interval=0,budget=64;
    unsigned serial=0;
    PartnerReply reply;
    bool flush(){
        if(tx.empty())return true;
        int n=::send(peer,tx.data(),int(tx.size()),0);
        if(n>0){tx.erase(0,n);return true;}
        return n<0&&WSAGetLastError()==WSAEWOULDBLOCK;
    }
    bool exchange(bool host){
        if(connecting){
            fd_set w,err;FD_ZERO(&w);FD_SET(peer,&w);err=w;
            timeval wait{};
            int ready=select(0,nullptr,&w,&err,&wait);
            if(ready<0||FD_ISSET(peer,&err))return false;
            if(!ready)return true;
            connecting=false;
        }
        if(!flush())return false;
        char buf[16384];
        for(int pass=0;pass<16;++pass){
            int n=recv(peer,buf,sizeof(buf),0);
            // Process a final complete view even if FIN follows in the same poll.
            if(!n)return rx.find('\n')!=string::npos;
            if(n<0)return WSAGetLastError()==WSAEWOULDBLOCK;
            rx.append(buf,n);
            if(rx.size()>(host?65536u:2097152u))return false;
        }
        return true;
    }
};

struct PartnerWire : PartnerSocket {
    SOCKET server=INVALID_SOCKET;
    std::array<PartnerSocket,6> clients{}; // Three commanders, spectator, two pending handshakes.
    std::array<string,5> invites{};
    std::unordered_map<int,int> loads;
    ~PartnerWire(){
        for(auto& client:clients)closePort(client.peer);
        closePort(peer);closePort(server);WSACleanup();
    }
    void refresh(){for(auto& client:clients)client.interval=0;}
    bool createInvites(int mask){
        for(int i=1;i<=4;++i)if(mask&(1<<i)){
            auto end=invites.begin()+i;
            do{
                invites[i]=invite();
                if(invites[i].empty())return false;
            }while(std::find(invites.begin(),end,invites[i])!=end);
        }
        return true;
    }
    void acceptGuests(){
        for(auto& client:clients)if(client.peer==INVALID_SOCKET){
            sockaddr_in addr{};int len=sizeof(addr);
            SOCKET conn=accept(server,reinterpret_cast<sockaddr*>(&addr),&len);
            if(conn==INVALID_SOCKET)return;
            client.token=nonce();
            if(!privateNetwork(ntohl(addr.sin_addr.s_addr))||client.token.empty()||!nonblocking(conn)){
                closePort(conn);continue;
            }
            client.peer=conn;client.tx="H "+build+" "+client.token+"\n";
        }
    }
};
#include "partner_view.h"

static bool validRoom(bool duel,int seats,int humans,bool pairs,bool watch){
    if(!duel)return seats==2&&humans==3&&!pairs&&!watch;
    if(seats<2||seats>4||humans<1||humans>=(1<<seats)||!(humans&1))return false;
    // No human support wing without a human lead in that army.
    return !pairs||(seats==4&&(!(humans&8)||(humans&2)));
}
vector<string> Partner::adapters(){
    WSADATA data;
    if(WSAStartup(MAKEWORD(2,2),&data))return {};
    auto addresses=addressesForHost();WSACleanup();
    return addresses;
}
void Partner::close(string why){
    joined=received=hosting=duel=false;wire.reset();notice=std::move(why);
    ready={};connected=1;lastOrder=-1;issued=replies=0;feedback.clear();
}
string Partner::inviteFor(int index)const{
    if(!hosting||!wire||index<1||index>4)return {};
    return wire->invites[index];
}
bool Partner::open(bool host,const string& requested,const string& key,bool headToHead,
                   int count,int mask,bool teams,bool watch){
    close("Could not open private room.");
    slot=0;seats=2;humans=3;pairs=allowSpectator=false;
    if(host&&!validRoom(headToHead,count,mask,teams,watch))return false;
    WSADATA data;
    if(WSAStartup(MAKEWORD(2,2),&data))return false;
    auto socket=std::make_shared<PartnerWire>();
    sockaddr_in dst{};
    if(!address(requested,dst))return false;
    dst.sin_port=htons(37432);
    auto& fd=host?socket->server:socket->peer;
    fd=::socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);
    if(fd==INVALID_SOCKET||!nonblocking(fd))return false;
    ip=requested;
    if(host){
        if(!socket->createInvites(mask|(watch?16:0)))return false;
        BOOL exclusive=TRUE;
        if(setsockopt(fd,SOL_SOCKET,SO_EXCLUSIVEADDRUSE,(char*)&exclusive,sizeof(exclusive))||
           bind(fd,reinterpret_cast<sockaddr*>(&dst),sizeof(dst))||listen(fd,6))return false;
        code=socket->invites[1];duel=headToHead;seats=count;humans=mask;pairs=teams;
        allowSpectator=watch;joined=humans==1;
        notice=duel?"Private room open":"Waiting for teammate";
    }else{
        code=key;
        if(code.size()!=8||code.find_first_not_of("0123456789")!=string::npos)return false;
        socket->connecting=connect(fd,reinterpret_cast<sockaddr*>(&dst),sizeof(dst))!=0;
        if(socket->connecting&&WSAGetLastError()!=WSAEWOULDBLOCK)return false;
        notice="Connecting...";
    }
    wire=socket;hosting=host;
    return true;
}
void Partner::setReady(bool value){
    if(!duel||!wire||live()||spectator())return;
    if(hosting){ready[0]=value;wire->refresh();}
    else if(received&&joined&&wire->tx.size()<8192)wire->tx+=value?"R 1\n":"R 0\n";
}
int Partner::passengers(const Game& g,const Entity& u)const{
    if(!wire||hosting)return g.cargoCount(u,true);
    auto it=wire->loads.find(u.id);
    return it==wire->loads.end()?0:it->second;
}
void Partner::send(const vector<int>& ids,int op,V p,int focus){
    if(!wire||hosting||!received||ids.empty())return;
    if(spectator()||!live()||wire->tx.size()>8192||ids.size()>128){
        lastOrder=0;++replies;
        feedback=spectator()?"Observer only":!live()?"Waiting for commanders":
            ids.size()>128?"Select at most 128 units":"Busy. Retry in a moment";
        return;
    }
    std::ostringstream s;
    s<<"O "<<op<<' '<<p.x<<' '<<p.z<<' '<<focus;
    for(int id:ids)s<<' '<<id;
    wire->tx+=s.str()+" 0\n";
}
void Partner::order(Game& g,const vector<int>& ids,int op,V p,int focus){
    if(!hosting){send(ids,op,p,focus);return;}
    PartnerRequest request{op,focus,p,ids};
    auto reply=request.valid(g)?partnerApply(g,request,*this,0):PartnerReply{0,"Choose units and a valid order"};
    lastOrder=reply.accepted;feedback=std::move(reply.feedback);++replies;
    if(lastOrder)++issued;
    if(wire)wire->refresh();
}
void Partner::publishResult(const Game& g){
    if(!wire||!hosting||!live()||g.winner<0)return;
    for(auto& client:wire->clients)if(client.index){
        client.tx+=allyView(g,*this,client,client.index);
        client.flush();
    }
}

// The guest only proves possession of an invitation. The host maps that
// invitation to a fixed slot, even if several connections arrive at once.
static bool assignSlot(Partner& room,PartnerSocket& client,const string& response){
    for(int i=1;i<=4;++i){
        auto& secret=room.wire->invites[i];
        if(secret.empty()||(room.connected&(1<<i)))continue;
        if(response!=proof(secret,client.token))continue;
        client.index=i;client.token.clear();
        room.connected|=1<<i;
        room.joined=(room.connected&room.humans)==room.humans;
        room.notice=room.duel?"Private room open":"Co-op connected";
        std::ostringstream ack;
        ack<<"A "<<i<<' '<<room.duel<<' '<<room.seats<<' '<<room.humans<<' '
           <<room.pairs<<' '<<room.allowSpectator<<'\n';
        client.tx+=ack.str();room.wire->refresh();
        return true;
    }
    return false;
}
static bool exactEnd(std::istringstream& stream){
    stream>>std::ws;
    return stream.eof();
}
static bool receiveCommand(Partner& room,PartnerSocket& client,Game& g,std::istringstream& s){
    string tag;s>>tag;
    if(!client.index){
        string response;
        return tag=="J"&&(s>>response)&&exactEnd(s)&&assignSlot(room,client,response);
    }
    if(tag=="K")return exactEnd(s);
    if(client.index==4)return false; // Observers can only send heartbeats.
    if(tag=="R"&&room.duel){
        bool value;
        if(!(s>>value)||!exactEnd(s))return false;
        // A late undo cannot interrupt a running match.
        if(!room.live()&&room.ready[client.index]!=value){
            room.ready[client.index]=value;room.wire->refresh();
        }
        return true;
    }
    if(tag!="O")return false;
    PartnerRequest request;
    if(!request.parse(s,g))return false;
    ++client.serial;
    if(client.budget<1)client.reply={0,"Busy. Retry in a moment"};
    else{
        client.budget-=1;
        client.reply=partnerApply(g,request,room,room.sideFor(client.index));
        if(client.reply.accepted)++room.issued;
    }
    client.interval=0;
    return true;
}
static bool receiveView(Partner& room,Game& g,std::istringstream& s){
    auto& w=*room.wire;
    string tag;s>>tag;
    if(room.joined)return tag=="V"&&readAllyView(g,s,room);
    if(w.token.empty()){
        string version;
        if(tag!="H"||!(s>>version>>w.token)||!exactEnd(s)||version!=build||w.token.size()!=32)return false;
        auto response=proof(room.code,w.token);
        if(response.empty())return false;
        w.tx="J "+response+"\n";
        return true;
    }
    int index,count,mask;
    bool duel,pairs,watch;
    if(tag!="A"||!(s>>index>>duel>>count>>mask>>pairs>>watch)||!exactEnd(s)||
       !validRoom(duel,count,mask,pairs,watch)||index<1||index>4||
       (index==4?!watch:!(mask&(1<<index))))return false;
    room.duel=duel;room.seats=count;room.humans=mask;room.slot=index;
    room.pairs=pairs;room.allowSpectator=watch;room.joined=true;
    return true;
}
static const char* pollPartner(Partner& room,PartnerSocket& w,Game& g,float seconds){
    w.interval-=seconds;w.silence+=seconds;w.budget=min(64.f,w.budget+seconds*32);
    if(w.silence>12||!w.exchange(room.hosting)||w.tx.size()>2097152){
        if(!room.hosting&&!room.joined&&!w.token.empty())return "Invite unavailable. Check the code and seat.";
        return "Connection lost.";
    }
    const size_t limit=room.hosting?2048u:2097152u;
    size_t start=0,cut;
    while((cut=w.rx.find('\n',start))!=string::npos){
        if(cut-start>limit||cut==start)return "Invalid packet.";
        std::istringstream s(w.rx.substr(start,cut-start));start=cut+1;
        if(room.hosting){
            if(!receiveCommand(room,w,g,s))return "Invalid request.";
        }else if(!receiveView(room,g,s))return room.joined?"Invalid view.":"Check both game builds.";
        w.silence=0;
    }
    if(start)w.rx.erase(0,start);
    return w.rx.size()>limit?"Invalid packet.":nullptr;
}
void Partner::pump(Game& g,float seconds){
    if(!wire)return;
    if(!hosting){
        if(auto reason=pollPartner(*this,*wire,g,seconds)){close(reason);return;}
        if(joined&&wire->interval<=0&&wire->tx.empty()){
            wire->tx="K\n";wire->interval=1;
        }
        return;
    }
    wire->acceptGuests();
    for(auto& client:wire->clients)if(client.peer!=INVALID_SOCKET){
        if(!pollPartner(*this,client,g,seconds))continue;
        if(client.index){
            connected&=~(1<<client.index);
            if(client.index!=4){
                joined=false;ready={};
                notice="Connection lost. Rejoin with the same code.";
            }
            wire->refresh();
        }
        closePort(client.peer);client={};
    }
    // Serialize only after every connection's input and disconnects have
    // settled, so the peers see the same ready state and game tick.
    for(auto& client:wire->clients)if(client.index&&client.interval<=0&&client.tx.empty()){
        client.tx=allyView(g,*this,client,client.index);
        client.interval=.125f;
    }
}
}
