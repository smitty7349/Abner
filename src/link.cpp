#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <bcrypt.h>
#include <iphlpapi.h>
#include <filesystem>
#include <fstream>
#include <sstream>
#include "link.h"
#include "templates.h"
#include "../build/version.h"
#pragma comment(lib,"ws2_32.lib")
#pragma comment(lib,"bcrypt.lib")
#pragma comment(lib,"iphlpapi.lib")

namespace riven {
namespace {
constexpr int port=37431, finalTick=600*ticksPerSecond, maxEvents=24000;
constexpr int watchSeat=-1, pendingSeat=-2;
const string build=string(ABNER_BUILD).substr(string(ABNER_BUILD).find_last_of(' ')+1);
string digits(int n){return std::to_string(n);}
bool validOrder(int n){return (n>=0&&n<int(std::size(Link::menu)))||(n>=Link::targets&&n<=Link::opening);}
bool validDivision(int n){return n>=0&&n<int(std::size(Link::groups));}
bool validTable(int mode,int map,int mask){
    return mode>=0&&mode<=Link::Free&&map>=0&&map<mapCount&&battlefields[map].frontier&&
        mask>0&&(mask&1)&&mask<(mode==Link::Duel?4:16)&&(mode!=Link::Pairs||mask==15);
}
bool privateNetwork(unsigned n){
    return n>>24==127||n>>24==10||n>>20==0xAC1||n>>16==0xC0A8||n>>16==0xA9FE;
}
bool address(const string& ip,sockaddr_in& addr){
    addr={};addr.sin_family=AF_INET;addr.sin_port=htons(port);
    return InetPtonA(AF_INET,ip.c_str(),&addr.sin_addr)==1&&privateNetwork(ntohl(addr.sin_addr.s_addr));
}
vector<string> addressesForHost(){
    vector<string> list;
    ULONG size=0;
    if(GetAdaptersInfo(nullptr,&size)==ERROR_BUFFER_OVERFLOW&&size<1024*1024){
        vector<char> buffer(size);
        auto adapters=reinterpret_cast<IP_ADAPTER_INFO*>(buffer.data());
        if(GetAdaptersInfo(adapters,&size)==NO_ERROR)for(auto p=adapters;p;p=p->Next){
            for(auto a=&p->IpAddressList;a;a=a->Next){
                sockaddr_in addr{};
                string ip=a->IpAddress.String;
                if(address(ip,addr)&&ip!="127.0.0.1")list.push_back(ip);
            }
        }
    }
    list.push_back("127.0.0.1");
    return list;
}
string hex(const unsigned char* bytes,int count){
    constexpr char alphabet[]="0123456789abcdef";
    string out;
    for(int i=0;i<count;++i){out+=alphabet[bytes[i]>>4];out+=alphabet[bytes[i]&15];}
    return out;
}
string nonce(){
    unsigned char bytes[16];
    if(BCryptGenRandom(nullptr,bytes,sizeof(bytes),BCRYPT_USE_SYSTEM_PREFERRED_RNG)!=0)return {};
    return hex(bytes,16);
}
string invite(){
    unsigned data=0;
    if(BCryptGenRandom(nullptr,reinterpret_cast<PUCHAR>(&data),sizeof(data),BCRYPT_USE_SYSTEM_PREFERRED_RNG)!=0)return {};
    return digits(10000000+int(data%90000000));
}
// An invitation is never sent as plaintext. This is for trusted LAN games,
// not a credential or an encrypted network transport.
string proof(string secret,string challenge){
    if(secret.empty())return "open";
    BCRYPT_ALG_HANDLE handle{};
    if(BCryptOpenAlgorithmProvider(&handle,BCRYPT_SHA256_ALGORITHM,nullptr,BCRYPT_ALG_HANDLE_HMAC_FLAG)!=0)return {};
    unsigned char out[32]{};
    auto ok=BCryptHash(handle,reinterpret_cast<PUCHAR>(secret.data()),ULONG(secret.size()),
        reinterpret_cast<PUCHAR>(challenge.data()),ULONG(challenge.size()),out,sizeof(out));
    BCryptCloseAlgorithmProvider(handle,0);
    return ok==0?hex(out,32):string{};
}
bool nonblocking(SOCKET sock){
    u_long flag=1;
    BOOL on=TRUE;
    return ioctlsocket(sock,FIONBIO,&flag)==0&&
           setsockopt(sock,IPPROTO_TCP,TCP_NODELAY,reinterpret_cast<char*>(&on),sizeof(on))==0;
}
void closePort(SOCKET& sock){if(sock!=INVALID_SOCKET){closesocket(sock);sock=INVALID_SOCKET;}}
struct Peer {
    SOCKET socket=INVALID_SOCKET;
    int seat=pendingSeat;
    ULONGLONG contact=GetTickCount64();
    float budget=8;
    string challenge,in,out;
    bool connecting=false;
    bool live()const{return socket!=INVALID_SOCKET;}
    bool authenticated()const{return seat!=pendingSeat;}
    void close(){closePort(socket);*this=Peer{};}
    void write(const string& line){if(out.size()<32768){out+=line;out+='\n';}}
    bool flush(){
        if(out.empty())return true;
        int count=send(socket,out.data(),int(out.size()),0);
        if(count>0){out.erase(0,count);return true;}
        return count<0&&WSAGetLastError()==WSAEWOULDBLOCK;
    }
    bool io(float seconds){
        if(!live())return false;
        budget=min(12.f,budget+8*seconds);
        if(GetTickCount64()-contact>15000||out.size()>=32768)return false;
        if(connecting){
            fd_set writable{},failed{};
            FD_SET(socket,&writable);FD_SET(socket,&failed);
            timeval zero{};
            int n=select(0,nullptr,&writable,&failed,&zero);
            if(n==SOCKET_ERROR||FD_ISSET(socket,&failed))return false;
            if(!n)return true;
            connecting=false;
        }
        if(!flush())return false;
        char buf[4096];
        int count=recv(socket,buf,sizeof(buf),0);
        if(count>0)in.append(buf,count);
        else if(count==0||WSAGetLastError()!=WSAEWOULDBLOCK)return false;
        return in.size()<8192;
    }
    template<class F> bool parse(F process){
        size_t end;
        int lines=0;
        while((end=in.find('\n'))!=string::npos){
            if(end>192||++lines>256)return false;
            std::istringstream rx(in.substr(0,end));
            in.erase(0,end+1);
            char op=0;
            if(!(rx>>op)||!process(op,rx))return false;
            rx>>std::ws;if(!rx.eof())return false;
            contact=GetTickCount64();
        }
        return in.size()<=192;
    }
};

namespace fs=std::filesystem;
fs::path localFile(int slot,const wchar_t* suffix){
    wchar_t base[32768];
    DWORD size=GetEnvironmentVariableW(L"LOCALAPPDATA",base,32768);
    if(!size||size>=32768||!fs::path(base).is_absolute())return {};
    return fs::path(base)/L"Abner"/(L"fronts-"+std::to_wstring(slot+1)+suffix);
}
bool saveLocal(const fs::path& file,const string& data){
    if(file.empty())return false;
    std::error_code ec;
    fs::create_directories(file.parent_path(),ec);if(ec)return false;
    auto tmp=file;tmp+=L"."+std::to_wstring(GetCurrentProcessId())+L".tmp";
    std::ofstream out(tmp);out<<data;out.close();
    if(out&&MoveFileExW(tmp.c_str(),file.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))return true;
    fs::remove(tmp,ec);return false;
}
}
struct LinkWire {
    bool ready=false;
    SOCKET server=INVALID_SOCKET;
    std::array<Peer,8> peers{};
    ULONGLONG heartbeat=GetTickCount64();
    float actions=8;
    explicit LinkWire(){WSADATA data{};ready=WSAStartup(MAKEWORD(2,2),&data)==0;}
    void stop(){for(auto& p:peers)p.close();closePort(server);heartbeat=0;}
    ~LinkWire(){stop();if(ready)WSACleanup();}
    void broadcast(const string& line){for(auto& p:peers)if(p.authenticated())p.write(line);}
};

void Link::enter(int slot){
    *this=Link{};profile=clamp(slot,0,2);open=true;
    wire=std::make_shared<LinkWire>();addresses=addressesForHost();
    if(!wire->ready)notice="Networking is unavailable on this PC.";
    std::error_code ec;
    last=fs::is_regular_file(localFile(profile,L".replay"),ec);
    for(int i=0;i<int(standings.size());++i){
        std::ifstream file(localFile(i,L".record"));
        int n,w,d,b;
        if(file>>n>>w>>d>>b&&n>=0&&n<10000000&&w>=0&&w<=n&&d>=0&&d<=n-w&&b>=0&&b<=12000)
            standings[i]={n,w,d,b};
    }
}
void Link::resetRoom(string reason){
    if(wire)wire->stop();
    stage=Setup;seat=-1;hosting=watch=confirm=paused=false;
    elapsed=exitTime=0;board.reset();events.clear();code.clear();notice=reason;field=0;
    mask=1;observers=0;
}
void Link::chooseSeat(bool observe){
    sockaddr_in addr{};
    if(!address(ip,addr)){notice="Enter the host's private IPv4 address.";field=1;return;}
    auto& peer=wire->peers[0];
    peer.socket=socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);peer.contact=GetTickCount64();
    if(!peer.live()||!nonblocking(peer.socket))return resetRoom("Could not open a connection.");
    if(connect(peer.socket,reinterpret_cast<sockaddr*>(&addr),sizeof(addr))!=0){
        if(WSAGetLastError()!=WSAEWOULDBLOCK)return resetRoom("Could not reach the host.");
        peer.connecting=true;
    }
    watch=observe;stage=Joining;field=0;notice="Waiting for the host to accept the invitation.";
}
bool Link::launchable()const{
    return validTable(mode,map,mask)&&(policy!=Competitive||mask==(1<<slots())-1);
}
void Link::seatChange(){
    mask=1;observers=0;
    for(auto& client:wire->peers){
        if(client.seat>=0)mask|=1<<client.seat;
        else if(client.seat==watchSeat)++observers;
    }
    for(auto& client:wire->peers)if(client.authenticated())
        client.write("L "+digits(client.seat)+" "+digits(mode)+" "+digits(map)+" "+
                     digits(policy)+" "+digits(mask)+" "+digits(observers));
}

void Link::begin(){
    initialMask=mask;events.clear();plans={};group=0;elapsed=0;confirm=false;saved=false;
    wire->actions=8;
    board=std::make_shared<Game>();auto& g=*board;
    g.nav.load(MapId(map));g.teams=false;g.players=mode==Free?4:2;
    g.stationary=true;g.difficulty=Difficulty::Medium;
    g.reset(MatchMode::Frontier,{10,0,0,1100,125,10});
    g.combatRewards=false; // Keep the timed Fronts economy independent of solo progression.
    for(int i=0;i<g.players;++i)g.bots[i]=true;
    for(int n=0;n<slots();++n)if(mask&(1<<n))g.bots[side(n)]=false;
    stage=Battle;
    notice=watch?"Spectating live":"V sets up your base. Select a force with Tab and send it to A–J.";
}

unsigned Link::fingerprint()const{
    unsigned h=2166136261u;
    auto add=[&](int x){h=(h^unsigned(x))*16777619u;};
    auto& g=*board;
    add(g.ticks);add(g.winner);add(mask);
    for(int i=0;i<g.players;++i){
        add(g.team[i].outpostTicks);add(int(g.team[i].metal*10));add(g.bots[i]);add(plans[i]);
    }
    for(auto& b:g.beacons){add(b.owner);add(int(b.claim*100));}
    for(auto& e:g.all){
        add(e.k);add(e.id);add(e.side);add(int(e.hp));add(int(e.p.x*100));add(int(e.p.z*100));
        add(int(e.queue.size()));add(int(e.orders.size()));add(int(e.progress*100));
    }
    return h;
}

namespace {
string encode(Link::Event e){
    return digits(e.tick)+" "+digits(e.seat)+" "+digits(e.order)+" "+digits(e.group);
}
bool readEvent(std::istream& in,Link::Event& e,int mask){
    return (in>>e.tick>>e.seat>>e.order>>e.group)&&e.seat>=0&&e.seat<4&&(mask&(1<<e.seat))&&
        (validOrder(e.order)||(e.order==Link::depart&&e.seat>0))&&validDivision(e.group);
}
bool selectedForce(const Entity& e,int division,bool idle){
    if(!e.up()||!trainedUnit(e.k)||e.reboot>0)return false;
    if(e.k==Engineer)return division==5&&idle;
    switch(division){
    case 1:return idle;
    case 2:return !e.plane()&&e.type().domain!=Sea;
    case 3:return e.type().domain==Sea;
    case 4:return e.plane();
    case 5:return false;
    default:return true;
    }
}
}
string Link::perform(int s,int order,int division){
    auto& g=*board;
    if(order==opening){
        plans[s]=plans[s]?0:1;
        return plans[s]?"Crew will build an economy and train two raiders.":"Opening canceled. Accepted orders stay queued.";
    }
    if(order>=targets){
        int beacon=order==recall?-1:order-targets;
        V p=beacon<0?g.nav.home(s):g.beacons[beacon].p;
        int n=0,eligible=0;
        for(auto& e:g.all){
            if(e.side!=s||!selectedForce(e,division,g.idle(e)))continue;
            V destination{};
            auto route=g.access(e.k,e.p,p,beacon<0?40.f:Beacon::radius,&destination);
            if(route==Access::Blocked||route==Access::Ferry)continue;
            if(division==6&&eligible++%2)continue;
            if(g.command(e,destination,false,0,false,beacon))++n;
        }
        if(!n)return "No reachable units in this group. Try Tab to switch.";
        return digits(n)+(beacon<0?" heading home":" heading to "+string(1,char('A'+beacon)));
    }
    Kind k=menu[order];
    bool buildSite=k>=Mine&&k<=ShieldHub;
    Kind line=buildSite?Engineer:k==Engineer?HQ:k<=Arty?Factory:k<=Ship?Yard:Field;
    Entity* bestLine=nullptr;
    int committed=0,buildings=0;
    for(auto& e:g.all)if(e.side==s&&e.hp>0){
        committed+=int(e.queue.size())+int(trainedUnit(e.k));
        buildings+=!trainedUnit(e.k);
        if(e.k==Engineer)for(auto& task:e.orders)if(task.planned!=MeshCount)++buildings;
        if(e.up()&&e.k==line&&(!bestLine||e.queue.size()+e.orders.size()<bestLine->queue.size()+bestLine->orders.size()))
            bestLine=&e;
    }
    if(!bestLine)return buildSite?"Train an engineer first.":string("Requires a completed ")+spec[line].name+".";
    if(buildSite){
        if(buildings>=48)return "Base limit reached (48 sites).";
        V center=k==Yard?g.harbor[s]:g.nav.home(s);
        auto sites=autoSites(g,*bestLine,k,1,center,false);
        if(sites.empty())return "No suitable site near HQ.";
        return g.stamp(*bestLine,sites,true,true);
    }
    if(committed>=64)return "Army limit reached (64 including orders).";
    return g.enqueue(*bestLine,k);
}

void Link::automatic(int s){
    // Advance only when an order has actually entered a normal production
    // queue. The existing scheduler still checks metal, power and tech.
    static constexpr int steps[]={0,0,1,2,3,1,10,10};
    int& step=plans[s];
    if(!step)return;
    int order=steps[step-1];
    if(perform(s,order,0).empty()){
        if(++step>int(std::size(steps)))step=0;
    }else if(order==1&&board->find(s,Engineer)){
        ++step; // All local ore is already claimed.
    }
    if(s==side(seat)&&!step)notice="Opening queued. Tab selects your force. A–J sends it.";
}

void Link::simulate(){
    auto& g=*board;
    if(g.ticks%10==0)for(int s=0;s<g.players;++s)if(!g.bots[s])automatic(s);
    g.step();
}

void Link::play(Event e){
    if(stage!=Playback)events.push_back(e);
    int s=side(e.seat);
    if(e.order==depart){
        mask&=~(1<<e.seat);
        bool vacant=true;
        for(int i=0;i<slots();++i)if((mask&(1<<i))&&side(i)==s)vacant=false;
        if(vacant){board->bots[s]=true;plans[s]=0;}
        notice="Seat "+digits(e.seat+1)+(vacant?" left. AI took command.":" left. Teammate retains command.");
        return;
    }
    auto message=perform(s,e.order,e.group);
    if(s==side(seat)||viewing()){
        if(message.empty()&&e.order<int(std::size(menu)))message=string(labels[e.order])+" queued.";
        notice=(seat==e.seat?"":"Seat "+digits(e.seat+1)+"  /  ")+message;
    }
}

void Link::sendOrder(int order){
    if(stage!=Battle||viewing()||!validOrder(order))return;
    if(events.size()>=maxEvents-4){notice="Match order limit reached.";return;}
    if(wire->actions<1){notice="Allow a moment for orders to catch up.";return;}
    --wire->actions;
    if(hosting){
        Event e{board->ticks,seat,order,group};
        play(e);wire->broadcast("E "+encode(e));
    }else wire->peers[0].write("O "+digits(order)+" "+digits(group));
}

void Link::save(){
    std::ostringstream out;
    out<<"ABNER_FRONTS "<<build<<" "<<mode<<" "<<map<<" "<<initialMask<<" "<<board->ticks<<" "
       <<fingerprint()<<" "<<events.size()<<"\n";
    for(auto e:events)out<<encode(e)<<"\n";
    saved=saveLocal(localFile(profile,L".replay"),out.str());
    if(saved)last=true;
}

// Only completed matches from a command seat contribute. Store local team
// first, so shared armies count once regardless of the number of players.
bool Link::readArmies(int slot,vector<Journal>& history){
    history.clear();
    auto path=localFile(slot,L".armies");
    std::error_code ec;
    if(!fs::exists(path,ec))return !ec;
    std::ifstream in(path);
    string magic;
    int n;
    if(!(in>>magic>>n)||magic!="FRONTS1"||n<1||n>10)return false;
    vector<Journal> saved(n);
    for(auto& j:saved)if(!(in>>j.players)||j.players<2||j.players>4||!j.readArmy(in)||!j.measured)return false;
    if(!(in>>std::ws).eof())return false;
    history.swap(saved);
    return true;
}
static bool rememberArmies(int profile,const Game& g,int own){
    vector<Journal> history;
    if(!Link::readArmies(profile,history))return false;
    if(history.size()==10)history.pop_back();
    Journal latest;
    latest.players=g.players;latest.armies=g.armies;latest.measured=true;
    if(own)std::swap(latest.armies[0],latest.armies[own]);
    std::ostringstream out;
    out<<"FRONTS1 "<<history.size()+1<<'\n'<<latest.players<<'\n';
    latest.writeArmy(out);
    for(auto& j:history){out<<j.players<<'\n';j.writeArmy(out);}
    return saveLocal(localFile(profile,L".armies"),out.str());
}
void Link::finish(){
    // Send the final clock before showing the replay and exit buttons.
    if(hosting)for(auto& p:wire->peers)if(p.authenticated())p.flush();
    stage=Review;confirm=false;save();
    notice=saved?"Replay saved for this profile.":"Replay could not be saved.";
    if(seat>=0&&!rememberArmies(profile,*board,side(seat)))notice+=" Could not save army totals.";
    if(policy!=Competitive||seat<0)return;
    if(mask!=initialMask){notice+=" Incomplete teams. No result recorded.";return;}
    auto& record=standings[profile];
    int n=record.played+1,w=record.wins+(board->winner==side(seat)),d=record.draws+(board->winner>=board->players);
    int peak=max(record.best,board->team[side(seat)].outpostTicks/ticksPerSecond);
    string entry=digits(n)+" "+digits(w)+" "+digits(d)+" "+digits(peak)+"\n";
    if(saveLocal(localFile(profile,L".record"),entry)){
        record={n,w,d,peak};
    }else notice+=" Standings could not be saved.";
}

void Link::replay(){
    auto path=localFile(profile,L".replay");
    std::error_code ec;
    auto size=fs::file_size(path,ec);
    if(ec||size>2*1024*1024){notice="No readable replay yet.";return;}
    std::ifstream file(path);
    string magic,version;
    int format,arena,seats,tick,count;
    unsigned hash;
    if(!(file>>magic>>version>>format>>arena>>seats>>tick>>hash>>count)||magic!="ABNER_FRONTS"||
       version!=build||!validTable(format,arena,seats)||tick!=finalTick||count<0||count>maxEvents){
        notice="Replay damaged or from another build.";return;
    }
    vector<Event> stream;
    int active=seats,previous=0,burst=0;
    for(int i=0;i<count;++i){
        Event e{};
        if(!readEvent(file,e,active)||e.tick<previous||e.tick>=tick){notice="Invalid replay order.";return;}
        burst=e.tick==previous?burst+1:1;
        if(burst>64){notice="Invalid replay timing.";return;}
        if(e.order==depart)active&=~(1<<e.seat);
        previous=e.tick;stream.push_back(e);
    }
    file>>std::ws;
    if(!file.eof()){notice="Invalid replay data.";return;}
    resetRoom("");
    mode=format;map=arena;mask=seats;policy=Invite;begin();
    stage=Playback;cursor=0;events=std::move(stream);lastTick=tick;lastHash=hash;
    paused=false;speed=1;notice="Replay   /   Space to pause, F to speed up, R to rewind.";
}

void Link::pump(float seconds){
    wire->actions=min(8.f,wire->actions+6*seconds);
    bool ping=GetTickCount64()-wire->heartbeat>=3000;
    if(ping)wire->heartbeat=GetTickCount64();
    if(hosting&&stage==Lobby){
        sockaddr_in source{};
        int length=sizeof(source);
        SOCKET sock=accept(wire->server,reinterpret_cast<sockaddr*>(&source),&length);
        if(sock!=INVALID_SOCKET){
            auto& peers=wire->peers;
            auto slot=std::find_if(peers.begin(),peers.end(),[](const auto& p){return !p.live();});
            auto challenge=nonce();
            if(!privateNetwork(ntohl(source.sin_addr.s_addr))||slot==peers.end()||challenge.empty()||!nonblocking(sock))
                closesocket(sock);
            else{
                slot->socket=sock;slot->challenge=challenge;slot->contact=GetTickCount64();
                slot->write("H "+build+" "+challenge);
            }
        }
    }
    for(auto& peer:wire->peers){
        if(!peer.live())continue;
        if(ping&&peer.authenticated())peer.write("P");
        string error="Connection closed. Check the host address and invite.";
        auto receive=[&](char op,std::istringstream& line)->bool{
            if(op=='P')return peer.authenticated();
            if(hosting){
                if(op=='A'&&!peer.authenticated()&&stage==Lobby){
                    string token;int see;
                    if(!(line>>token>>see)||see<0||see>1||token.empty()||token!=proof(code,peer.challenge))return false;
                    peer.seat=watchSeat;
                    if(!see){
                        int first=1;
                        while(first<slots()&&(mask&(1<<first)))++first;
                        if(first==slots())return false;
                        peer.seat=first;
                    }
                    seatChange();
                    return true;
                }
                if(op=='O'&&peer.seat>=0&&(stage==Battle||stage==Review)){
                    int order,division;
                    if(!(line>>order>>division)||!validOrder(order)||!validDivision(division))return false;
                    if(stage==Review||events.size()>=maxEvents-4||peer.budget<1)return true;
                    --peer.budget;
                    Event e{board->ticks,peer.seat,order,division};
                    play(e);wire->broadcast("E "+encode(e));
                    return true;
                }
                return false;
            }
            if(op=='H'&&stage==Joining&&peer.challenge.empty()){
                string version,challenge;
                if(!(line>>version>>challenge)||challenge.size()!=32||version!=build){
                    error="Incompatible host. Both PCs need the same build.";return false;
                }
                peer.challenge=challenge;
                auto token=proof(code,challenge);
                if(token.empty())return false;
                peer.write("A "+token+" "+digits(watch?1:0));
                return true;
            }
            if(op=='L'&&(stage==Joining||stage==Lobby)&&!peer.challenge.empty()){
                int player,format,arena,access,roster,audience;
                if(!(line>>player>>format>>arena>>access>>roster>>audience)||
                   format<0||format>Free||access<0||access>Competitive||(access==Competitive&&format==Coop)||
                   (access==OpenRoom)!=code.empty()||arena<0||arena>=mapCount||
                   !battlefields[arena].frontier||audience<0||audience>8||!(roster&1)||roster<1||
                   roster>=(format==Duel?4:16)||(watch?player!=watchSeat:
                     player<1||player>=(format==Duel?2:4)||!(roster&(1<<player))))return false;
                mode=format;map=arena;policy=access;mask=roster;observers=audience;
                seat=peer.seat=player;stage=Lobby;
                notice=watch?"Watching the next match.":"Connected. The host will start the match.";
                return true;
            }
            if(op=='B'&&stage==Lobby&&launchable()){begin();return true;}
            if(stage!=Battle)return false;
            if(op=='E'){
                Event e{};
                if(!readEvent(line,e,mask)||e.tick!=board->ticks||events.size()>=maxEvents||
                   (events.size()>=64&&events[events.size()-64].tick==e.tick))return false;
                play(e);return true;
            }
            if(op=='T'){
                int tick;unsigned hash;
                if(!(line>>tick>>hash)||tick<=board->ticks||tick>finalTick||tick>board->ticks+8)return false;
                while(board->ticks<tick&&board->winner<0)simulate();
                if(tick!=board->ticks||hash!=fingerprint()){
                    error="Synchronization lost at tick "+digits(tick)+". Check that every PC runs the same build.";
                    return false;
                }
                if(board->winner>=0)finish();
                return true;
            }
            return false;
        };
        if(!peer.io(seconds)||!peer.parse(receive)){
            int old=peer.seat;
            peer.close();
            if(!hosting){
                if(stage!=Review)resetRoom(error);
                return;
            }
            if(stage==Lobby&&old!=pendingSeat)seatChange();
            if(stage==Battle&&old>=0){
                Event e{board->ticks,old,depart,0};
                play(e);wire->broadcast("E "+encode(e));
            }
        }
    }
}

void Link::update(float seconds){
    if(!open||stage==Setup)return;
    seconds=clamp(seconds,0.f,.3f);
    if(confirm&&(exitTime-=seconds)<=0)confirm=false;
    if(stage!=Playback)pump(seconds);
    if(stage==Battle&&hosting){
        elapsed+=seconds;
        int start=board->ticks;
        while(elapsed>=dt&&board->winner<0){elapsed-=dt;simulate();}
        if(start!=board->ticks)
            wire->broadcast("T "+digits(board->ticks)+" "+std::to_string(fingerprint()));
        if(board->winner>=0)finish();
    }else if(stage==Playback&&!paused){
        elapsed+=seconds*speed;
        while(elapsed>=dt&&board->ticks<lastTick&&board->winner<0){
            while(cursor<events.size()&&events[cursor].tick==board->ticks)play(events[cursor++]);
            elapsed-=dt;simulate();
        }
        if(board->winner>=0||board->ticks>=lastTick){
            paused=true;
            notice=cursor==events.size()&&fingerprint()==lastHash?"Replay complete. Final result verified.":
                "Replay mismatch. This recording did not reproduce the original result.";
        }
    }
}

void Link::action(int id){
    if(!open)return;
    if(stage==Setup&&id==Records){records=!records;return;}
    if(records){if(id==Leave)records=false;return;}
    if(id==Leave){
        if(stage==Setup){wire.reset();open=false;return;}
        if(stage==Battle&&!confirm){exitTime=5;confirm=true;return;}
        return resetRoom("Left the room.");
    }
    if(id==CancelLeave){confirm=false;return;}
    if(confirm)return;
    if(id==PlayLast&&((stage==Setup&&last)||(stage==Review&&saved)))return replay();
    if(stage==Setup){
        notice.clear();field=0;
        switch(id){
        case Host:{
            if(!wire->ready){notice="Networking unavailable.";break;}
            sockaddr_in addr{};
            if(!address(addresses[adapter],addr)){notice="Choose another adapter.";break;}
            code=policy==OpenRoom?"":invite();
            if(policy!=OpenRoom&&code.empty()){notice="Invite unavailable.";break;}
            auto& server=wire->server;
            server=socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);
            BOOL exclusive=TRUE;
            if(server==INVALID_SOCKET||
               setsockopt(server,SOL_SOCKET,SO_EXCLUSIVEADDRUSE,reinterpret_cast<char*>(&exclusive),sizeof(exclusive))||
               !nonblocking(server)||bind(server,reinterpret_cast<sockaddr*>(&addr),sizeof(addr))||listen(server,8))
                return resetRoom("Could not host at that address. Choose a different adapter.");
            hosting=true;stage=Lobby;seat=0;
            notice=policy==OpenRoom?"Open to peers at this LAN address.":"Share the address and invite with your group.";
            return;
        }
        case Join:case Watch:
            if(!wire->ready){notice="Networking unavailable.";break;}
            chooseSeat(id==Watch);break;
        case NextFormat:
            mode=(mode+1)%4;
            if(mode==Coop&&policy==Competitive)policy=Invite;
            break;
        case NextMap:
            do{map=(map+1)%mapCount;}while(!battlefields[map].frontier);
            break;
        case NextAccess:policy=(policy+1)%(mode==Coop?2:3);break;
        case NextIP:adapter=(adapter+1)%int(addresses.size());break;
        case EditAddress:field=1;break;
        case EditCode:field=2;break;
        }
    }else if(stage==Lobby&&hosting&&id==Go){
        if(!launchable()){notice="This format needs all commander seats filled.";return;}
        closePort(wire->server);
        for(auto& p:wire->peers)if(!p.authenticated())p.close();
        wire->broadcast("B");begin();
    }else if(stage==Battle&&!viewing()){
        if(id==NextGroup)group=(group+1)%int(std::size(groups));
        else if(id>=Order)sendOrder(id-Order);
    }else if(stage==Playback){
        if(id==PauseReplay&&board->winner<0)paused=!paused;
        if(id==FastReplay)speed=speed==1?4:speed==4?12:speed==12?32:1;
        if(id==ResetReplay)replay();
    }
}

void Link::key(int keyCode){
    if(keyCode==VK_ESCAPE)return action(Leave);
    if(confirm){if(keyCode==VK_RETURN)action(CancelLeave);return;}
    if(stage==Setup){
        switch(keyCode){
        case 'L':return action(Records);
        case 'F':return action(NextFormat);
        case 'M':return action(NextMap);
        case 'P':return action(NextAccess);
        case 'N':return action(NextIP);
        case 'H':return action(Host);
        case 'J':case VK_RETURN:return action(Join);
        case 'S':return action(Watch);
        case 'R':return action(PlayLast);
        case VK_TAB:return action(field==1?EditCode:EditAddress);
        }
        if(records)return;
        if(keyCode>=VK_NUMPAD0&&keyCode<=VK_NUMPAD9)keyCode='0'+keyCode-VK_NUMPAD0;
        if(!field)field=1;
        auto& target=field==1?ip:code;
        if(keyCode==VK_BACK&&!target.empty())target.pop_back();
        if(keyCode==VK_DELETE)target.clear();
        if(target.size()<(field==1?15u:8u)){
            if(keyCode>='0'&&keyCode<='9')target+=char(keyCode);
            if((keyCode==VK_OEM_PERIOD||keyCode==VK_DECIMAL)&&field==1)target+='.';
        }
    }else if(stage==Lobby&&keyCode==VK_RETURN)action(Go);
    else if(stage==Battle&&!viewing()){
        if(keyCode==VK_TAB)return action(NextGroup);
        if(keyCode==VK_SPACE)return action(Order+recall);
        if(keyCode=='V')return action(Order+opening);
        if(keyCode>='A'&&keyCode<='J')return action(Order+targets+keyCode-'A');
        for(int i=0;i<int(std::size(menu));++i)if(keyCode==keys[i])return action(Order+i);
    }else if(stage==Review&&keyCode=='R')action(PlayLast);
    else if(stage==Playback){
        if(keyCode==VK_SPACE)action(PauseReplay);
        if(keyCode=='F')action(FastReplay);
        if(keyCode=='R')action(ResetReplay);
    }
}
}

#include "partner_wire.h"
