#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include "link.h"

using namespace riven;
namespace fs=std::filesystem;
namespace {
void require(bool result,const string& message){
    if(!result)throw std::runtime_error(message);
}
void host(Link& l,int mode,int policy){
    l.enter();
    l.adapter=int(l.addresses.size())-1;
    require(l.addresses[l.adapter]=="127.0.0.1","Test must bind loopback only");
    l.mode=mode;l.policy=policy;l.key('H');
    require(l.stage==Link::Lobby,"Cannot open loopback host. "+l.notice);
}
void join(Link& peer,const string& code,bool watch=false){
    peer.enter();
    for(char c:string("127.0.0.1"))peer.key(c=='.'?VK_OEM_PERIOD:c);
    peer.key(VK_TAB);
    for(char c:code)peer.key(c);
    peer.key(watch?'S':'J');
    require(peer.stage==Link::Joining,"Address or code entry failed");
}
void settle(vector<Link*> links){
    for(int i=0;i<72;++i){
        for(auto l:links)l->update(.015f);
        if(i%12==0)Sleep(1);
    }
}
void checkRooms(){
    Link server,guest,other,observer,extra;
    guest.enter();guest.ip="192.0.2.240";guest.key('J');
    require(guest.stage==Link::Setup,"Attempted a non-private address");
    host(server,Link::Pairs,Link::Invite);
    require(server.code.size()==8,"Missing invite");
    server.key(VK_RETURN);
    require(server.stage==Link::Lobby,"2 vs 2 launched without four players");
    join(guest,"00000000");settle({&server,&guest});
    require(guest.stage==Link::Setup&&server.mask==1,"Accepted a wrong invite");
    join(guest,server.code);join(other,server.code);join(extra,server.code);join(observer,server.code,true);
    settle({&server,&guest,&other,&extra,&observer});
    require(server.mask==15&&server.observers==1&&observer.seat==-1,"Missing seats or spectator");
    server.key(VK_RETURN);
    settle({&server,&guest,&other,&extra,&observer});
    require(observer.stage==Link::Battle&&guest.stage==Link::Battle&&other.stage==Link::Battle&&extra.stage==Link::Battle,"Not all players started");
    require(guest.side(1)==guest.side(3)&&guest.side(2)==0,"Incorrect team assignment");
    observer.key('1');settle({&server,&observer,&guest,&other,&extra});
    require(server.board->find(0,HQ)->queue.empty(),"Spectator issued commands");
    guest.key(VK_ESCAPE);guest.key(VK_ESCAPE);
    other.key(VK_ESCAPE);other.key(VK_ESCAPE);
    extra.key(VK_ESCAPE);extra.key(VK_ESCAPE);
    settle({&server,&observer});
    require(server.mask==1&&server.board->bots[1]&&observer.board->bots[1],"Lost seat did not switch to AI");
    server.key(VK_ESCAPE);server.key(VK_ESCAPE);settle({&observer});
    require(observer.stage==Link::Setup,"Spectator still connected");
    host(server,Link::Coop,Link::OpenRoom);join(guest,"");settle({&server,&guest});
    server.key(VK_RETURN);settle({&server,&guest});guest.key('1');settle({&server,&guest});
    require(server.board->bots[1]&&!server.board->find(0,HQ)->queue.empty(),"Shared HQ did not process the guest's command");
    guest.key(VK_ESCAPE);guest.key(VK_ESCAPE);
    server.key(VK_ESCAPE);server.key(VK_ESCAPE);
    host(server,Link::Free,Link::Invite);server.key(VK_RETURN);
    require(server.board&&server.board->players==4&&server.board->bots[3],"Free for all AI fill failed");
}
void checkReplayBounds(const fs::path& root){
    Link l;
    l.enter(1);
    require(!l.last&&l.standings[1].played==0,"Profile records leaked between slots");
    auto path=root/L"Abner"/L"fronts-1.replay";
    string magic,version;
    {std::ifstream file(path);require(bool(file>>magic>>version),"No replay to test");}
    string prefix=magic+" "+version+" 0 3 3 12000 123 ";
    for(string line:{"1\n0 0 999 0","1\n0 4 2 0","1\n0 0 3 99","1\n12000 0 1 1",
                     "2\n1 1 32 0\n2 1 1 1","2\n210 0 1 1\n123 0 1 1","25000","0\nextra"}){
        {std::ofstream file(path);file<<prefix<<line;}
        l.enter();l.key('R');
        require(l.stage==Link::Setup&&!l.board,"Accepted invalid replay");
    }
}
void duel(Link& l,bool hosting){
    bool opened=false,dispatched=false;
    int timeout=0;
    while(l.stage!=Link::Review&&++timeout<30000){
        require(l.stage!=Link::Setup,"Connection lost. "+l.notice);
        if(hosting&&l.stage==Link::Lobby&&l.mask==3)l.key(VK_RETURN);
        if(l.stage==Link::Battle){
            require(l.seat==int(!hosting)&&l.board->beacons.size()==10,"Wrong seat or objectives");
            if(!opened){l.key('V');opened=true;}
            if(!dispatched&&l.board->ticks>2000){
                require(l.board->find(l.seat,Power)&&l.board->find(l.seat,Mine)&&l.board->find(l.seat,Factory)&&
                        l.board->find(l.seat,Raider),"Opening did not produce a functioning army");
                l.key(hosting?'A':'J');l.key('W');dispatched=true;
            }
        }
        l.update(hosting&&opened?.25f:.012f);
        if(timeout%8==0)Sleep(1);
    }
    require(l.stage==Link::Review&&dispatched&&l.saved&&l.standings[0].played==1,"Duel or save incomplete. "+l.notice);
    require(l.board->ticks==12000&&l.board->find(0,Tank)&&l.board->find(1,Tank),"Duel ended early or orders missing");
    unsigned hash=l.fingerprint();
    // A host can choose Replay immediately after the final tick.
    l.key('R');require(l.stage==Link::Playback,"Replay did not start");
    l.key(VK_SPACE);l.update(.25f);require(l.board->ticks==0,"Replay did not pause");
    l.key(VK_SPACE);l.key('F');l.key('F');l.key('F');
    for(int i=0;i<100&&!l.paused;++i)l.update(.25f);
    require(l.board->winner>=0&&l.fingerprint()==hash&&l.standings[0].played==1,"Duel replay diverged");
    l.enter();
    require(l.last&&l.standings[0].played==1,"Replay or record missing");
    l.key('L');require(l.records,"Leaderboard unavailable");
    l.key(VK_ESCAPE);require(!l.records&&l.open,"Leaderboard exit closed Multiplayer");
    l.key('R');require(l.stage==Link::Playback,"Replay did not reload");
    std::cout<<(hosting?"Host":"Guest")<<" verified tick 12000, checksum "<<hash<<std::endl;
}
void run(){
    checkRooms();
    Link l;host(l,Link::Duel,Link::Competitive);
    wchar_t path[32768]{};
    require(GetModuleFileNameW(nullptr,path,32768)!=0,"Missing executable path");
    auto args=L"\""+std::wstring(path)+L"\" "+std::wstring(l.code.begin(),l.code.end());
    STARTUPINFOW startup{};startup.cb=sizeof(startup);startup.dwFlags=STARTF_USESTDHANDLES;
    startup.hStdOutput=GetStdHandle(STD_OUTPUT_HANDLE);
    startup.hStdError=GetStdHandle(STD_ERROR_HANDLE);
    startup.hStdInput=GetStdHandle(STD_INPUT_HANDLE);
    PROCESS_INFORMATION process{};
    require(CreateProcessW(path,args.data(),nullptr,nullptr,TRUE,CREATE_NO_WINDOW,nullptr,nullptr,&startup,&process)!=0,"Could not launch guest");
    CloseHandle(process.hThread);duel(l,true);
    DWORD status=1;
    require(WaitForSingleObject(process.hProcess,20000)==WAIT_OBJECT_0&&GetExitCodeProcess(process.hProcess,&status)&&status==0,
            "Guest process failed");
    CloseHandle(process.hProcess);
}
}
int main(int argc,char** argv){
    try{
        // Never access a commander's actual profile, including for a guest process.
        auto root=fs::temp_directory_path()/(L"abner-link-test-"+std::to_wstring(GetCurrentProcessId())+L"-"+std::to_wstring(GetTickCount64()));
        require(fs::create_directory(root)&&SetEnvironmentVariableW(L"LOCALAPPDATA",root.c_str()),"Could not isolate data");
        if(argc==2){Link l;join(l,argv[1]);duel(l,false);}
        else run();
        vector<Journal> history;
        require(Link::readArmies(0,history)&&history.size()==1&&history[0].players==2,"Expected exactly one live match in local history");
        require(Link::readArmies(1,history)&&history.empty(),"Cross-profile army totals");
        checkReplayBounds(root);
        fs::remove(root/L"Abner"/L"fronts-1.armies");
        fs::remove(root/L"Abner"/L"fronts-1.record");
        fs::remove(root/L"Abner"/L"fronts-1.replay");
        fs::remove(root/L"Abner");fs::remove(root);
        return 0;
    }catch(const std::exception& e){
        std::cerr<<e.what()<<std::endl;
        return 1;
    }
}
