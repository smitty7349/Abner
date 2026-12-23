// Included at the end of link.cpp. Uses the same private address policy,
// nonblocking sockets, invite generation and challenge proof as Fronts.
#include "partner.h"
#include <iomanip>
#include <unordered_map>
namespace riven {
#include "partner_order.h"
struct PartnerSocket {
    SOCKET server=INVALID_SOCKET,peer=INVALID_SOCKET;
    string rx,tx,token;
    bool connecting=false;
    float silence=0,interval=0,budget=64;
    unsigned serial=0;
    PartnerReply reply;
    std::unordered_map<int,int> loads;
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
            // Process a final complete view even if FIN follows in the same poll.
            if(!n)return rx.find('\n')!=string::npos;
            if(n<0)return WSAGetLastError()==WSAEWOULDBLOCK;
            rx.append(buf,n);
            if(rx.size()>2097152)return false;
        }
        return true;
    }
};
#include "partner_view.h"
vector<string> Partner::adapters(){
    WSADATA data;
    if(WSAStartup(MAKEWORD(2,2),&data))return {};
    auto addresses=addressesForHost();WSACleanup();
    return addresses;
}
void Partner::close(string why){
    joined=received=hosting=duel=false;wire.reset();notice=std::move(why);
    ready={};lastOrder=-1;issued=replies=0;feedback.clear();
}
bool Partner::open(bool host,const string& requested,const string& key,bool headToHead){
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
    if(code.size()!=8||code.find_first_not_of("0123456789")!=string::npos)return false;
    if(host){
        BOOL exclusive=TRUE;
        if(setsockopt(fd,SOL_SOCKET,SO_EXCLUSIVEADDRUSE,(char*)&exclusive,sizeof(exclusive))||
           bind(fd,reinterpret_cast<sockaddr*>(&dst),sizeof(dst))||listen(fd,1))return false;
    }else{
        socket->connecting=connect(fd,reinterpret_cast<sockaddr*>(&dst),sizeof(dst))!=0;
        if(socket->connecting&&WSAGetLastError()!=WSAEWOULDBLOCK)return false;
    }
    wire=socket;hosting=host;duel=host&&headToHead;notice=host?"Waiting for teammate":"Connecting...";
    return true;
}

void Partner::setReady(bool value){
    if(!duel||!wire||live())return;
    if(hosting){ready[0]=value;wire->interval=0;}
    else if(received&&joined)wire->tx+=value?"R 1\n":"R 0\n";
}
int Partner::passengers(const Game& g,const Entity& u)const{
    if(!wire||hosting)return g.cargoCount(u,true);
    auto it=wire->loads.find(u.id);
    return it==wire->loads.end()?0:it->second;
}
void Partner::send(const vector<int>& ids,int op,V p,int focus){
    if(!wire||hosting||!received||ids.empty())return;
    if(!live()||wire->tx.size()>8192||ids.size()>128){
        lastOrder=0;++replies;
        feedback=!live()?"Waiting for both players":ids.size()>128?"Select at most 128 units":"Busy. Retry in a moment";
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
    if(wire)wire->interval=0;
}
void Partner::publishResult(const Game& g){
    // Queue the verdict immediately behind any pending bytes. The host
    // might return home before the next periodic snapshot is due.
    if(!wire||!hosting||!live()||g.winner<0)return;
    wire->tx+=allyView(g,*this);
    wire->exchange();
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
        w.peer=conn;w.tx="H "+build+" "+w.token+(duel?" 1\n":" 0\n");w.silence=0;w.budget=64;
    }
    auto lost=[&](string reason){
        if(!hosting)close(reason);
        else{
            closePort(w.peer);w.rx.clear();w.tx.clear();w.token.clear();joined=false;ready={};w.serial=0;w.reply={};
            notice=reason+" Rejoin with the same code.";
        }
    };
    w.interval-=seconds;w.silence+=seconds;w.budget=min(64.f,w.budget+seconds*32);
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
                joined=true;notice=duel?"Rival connected":"Co-op connected";w.interval=0;
            }else{
                if(tag!="H"||!(s>>value>>w.token>>duel)||value!=build||w.token.size()!=32)return lost("Build mismatch.");
                w.tx="J "+proof(code,w.token)+"\n";joined=true;
            }
        }else if(tag=="V"&&!hosting){
            if(!readAllyView(g,s,*this))return lost("Invalid view.");
        }else if(tag=="R"&&hosting&&duel){
            bool value;
            if(!(s>>value))return lost("Invalid ready status.");
            s>>std::ws;if(!s.eof())return lost("Invalid ready status.");
            // A delayed undo-ready cannot interrupt a running match.
            if(!live()){ready[1]=value;w.interval=0;}
        }else if(tag=="O"&&hosting){
            PartnerRequest request;
            if(!request.parse(s,g))return lost("Invalid order.");
            ++w.serial;
            if(w.budget<1)w.reply={0,"Busy. Retry in a moment"};
            else{
                w.budget-=1;
                w.reply=partnerApply(g,request,*this,duel?1:0);
                if(w.reply.accepted)++issued;
            }
            w.interval=0;
        }else if(tag!="K"||!hosting)return lost("Unexpected packet.");
        s>>std::ws;if(!s.eof())return lost("Invalid packet.");
        w.silence=0;
    }
    if(joined&&w.interval<=0&&w.tx.empty()){
        w.tx=hosting?allyView(g,*this):"K\n";w.interval=hosting?.125f:1.f;
    }
}
}
