// One private Frontier battle per process. The host binds seats to connections,
// advances the clock, and asks for a separate, contact-filtered view per player.
#include "partner.h"
#include <charconv>
#include <iomanip>
#include <initializer_list>
#ifndef __wasi__
#include <iostream>
#endif
#include <sstream>
namespace riven {
#include "partner_order.h"
}

namespace {
using namespace riven;
using std::ostringstream;

string quote(const string& value){
    string out="\"";
    for(unsigned char c:value){
        if(c=='"'||c=='\\')out+='\\';
        out+=c<32?' ':char(c);
    }
    return out+'"';
}
string fail(const string& why){return "{\"error\":"+quote(why)+"}";}
struct Comma {
    bool first=true;
    const char* operator()(){if(!first)return ",";first=false;return "";}
};

string catalog(){
    ostringstream out;
    out<<"{\"kinds\":[";
    for(int i=0;i<MeshCount;++i){
        const Kind k=Kind(i);
        const auto& s=spec[k];
        const auto size=footprint(k);
        if(i)out<<',';
        out<<"{\"name\":"<<quote(k==HQ?"Command Center":s.name?s.name:"")
           <<",\"hint\":"<<quote(k==HQ?"Trains engineers and builds nearby reactors":s.hint?s.hint:"")
           <<",\"domain\":"<<int(s.domain)<<",\"size\":"<<s.size
           <<",\"cost\":"<<s.cost<<",\"seconds\":"<<s.seconds<<",\"range\":"<<s.range
           <<",\"power\":"<<drain(k)<<",\"supply\":"<<supply(k)
           <<",\"fw\":"<<size.x<<",\"fh\":"<<size.z
           <<",\"heavy\":"<<std::boolalpha<<heavy(k)<<",\"train\":[";
        if(producer(k))for(int j=0;j<slotsFor(k);++j)
            out<<(j?",":"")<<int(product(k,j));
        out<<"],\"build\":[";
        if(k==HQ)out<<int(Power);
        if(k==Engineer)for(int j=Mine;j<=ShieldHub;++j)out<<(j==Mine?"":",")<<j;
        out<<"]}";
    }
    return out.str()+"]}";
}

// Generate once before the first tick so a reconnect cannot reveal distant
// harvesting or combat damage through the static scenery layer.
string landscape(const Game& g){
    const auto& nav=g.nav;
    ostringstream out;
    out<<std::fixed<<std::setprecision(2)
       <<"{\"name\":"<<quote(nav.name())<<",\"width\":"<<nav.W<<",\"height\":"<<nav.H
       <<",\"biome\":"<<nav.biome()<<",\"terrain\":\"";
    for(auto surface:nav.tiles)out<<char('0'+int(surface));
    out<<"\",\"heights\":\"";
    for(int i=0;i<nav.N;++i)out<<char('0'+clamp(int(std::round(2*nav.height(nav.pos(i)))),0,9));
    out<<"\",\"starts\":[";
    for(int i=0;i<g.players;++i){
        const V p=nav.home(i);
        out<<(i?",":"")<<'['<<p.x<<','<<p.z<<']';
    }
    out<<"],\"ores\":[";
    Comma ore,prop;
    for(auto p:g.seams)out<<ore()<<'['<<p.x<<','<<p.z<<']';
    out<<"],\"scenery\":[";
    for(const auto& s:g.scenery)
        out<<prop()<<'['<<int(s.k)<<','<<s.p.x<<','<<s.p.z<<','<<s.size<<','<<s.yaw<<']';
    return out.str()+"]}";
}

struct Battle {
    Game g;
    Partner room;
    int humans=0;
    string map;

    string status()const{
        return "{\"ok\":true,\"ticks\":"+std::to_string(g.ticks)+",\"winner\":"+std::to_string(g.winner)+"}";
    }

    string init(const vector<int>& a){
        // LAN clients and earlier match journals send only the first four
        // fields. Match options and career ranks are complete optional blocks.
        if(humans||(a.size()!=4&&a.size()!=10&&a.size()!=14)||
           a[0]<2||a[0]>4||a[1]<1||a[1]>a[0]||
           a[2]<0||a[2]>=12||a[3]<0||a[3]>999999)return fail("Invalid battle setup");
        MatchRules rules{10,0,0,700,100,10};
        Difficulty difficulty=Difficulty::Medium;
        if(a.size()>=10){
            const auto allowed=[](int v,std::initializer_list<int> choices){
                return std::find(choices.begin(),choices.end(),v)!=choices.end();
            };
            rules={a[5],a[7],0,a[6],a[9],a[8]};
            if(a[4]<0||a[4]>2||!allowed(rules.minutes,{10,15,20,30})||
               !allowed(rules.metal,{500,700,1000,2000})||!allowed(rules.points,{0,2000,4000,8000})||
               !allowed(rules.pace,{75,100,125,150})||!validRules(MatchMode::Frontier,rules))
                return fail("Invalid Frontier match settings");
            difficulty=Difficulty(a[4]);
            for(size_t i=10;i<a.size();++i)
                if(a[i]<0||a[i]>10)return fail("Invalid career rank");
        }
        const int players=a[0], mask=(1<<a[1])-1;
        const int index=a[2]<2?int(MapId::Badlands)+a[2]:int(MapId::Compass)+a[2]-2;
        g.nav.load(MapId(index),a[3],false);
        g.lineup(players-2);
        g.stationary=true;
        g.difficulty=difficulty;
        g.reset(MatchMode::Frontier,rules);
        g.configureDuel(mask);
        if(a.size()==14)for(int seat=0;seat<a[1];++seat)
            g.team[seat].metal=float((rules.metal*(100+a[10+seat])+50)/100);
        room.hosting=room.duel=true;
        room.seats=players;
        room.humans=room.connected=mask;
        room.ready.fill(true);
        humans=a[1];
        map=landscape(g);
        return status();
    }


    void unit(ostringstream& out,const Entity& e,int seat){
        out<<"{\"id\":"<<e.id<<",\"k\":"<<int(e.k)<<",\"model\":"<<int(e.model())
           <<",\"side\":"<<e.side<<",\"x\":"<<e.p.x<<",\"z\":"<<e.p.z<<",\"face\":"<<e.face
           <<",\"hp\":"<<e.hp<<",\"maxHp\":"<<e.type().hp<<",\"shield\":"<<e.shield
           <<",\"tier\":"<<e.tier<<",\"progress\":"<<e.progress<<",\"moving\":"<<e.moving;
        if(e.side==seat){
            static constexpr const char* jobs[]={"Idle","Running","Power","Metal","Tech"};
            const float work=e.queue.empty()?0.f:clamp(e.built/e.queue.front().seconds(),0.f,1.f);
            const auto* leader=g.following(e);
            out<<",\"orders\":"<<e.orders.size()<<",\"stance\":"<<int(e.stance)
               <<",\"follow\":"<<(leader?leader->id:0)
               <<",\"idle\":"<<g.idle(e)<<",\"cost\":"<<(e.upgradeable()&&e.tier<3?e.upgradeCost():0)
               <<",\"upgradePending\":"<<e.upgradePending<<",\"job\":\""<<jobs[int(e.job)]
               <<"\",\"cargo\":"<<(transport(e.k)?g.cargoCount(e,true):0)
               <<",\"work\":"<<work<<",\"queue\":[";
            Comma order;
            for(const auto& task:e.queue)out<<order()<<int(task.kind);
            out<<']';
        }
        out<<'}';
    }

    string state(int seat){
        ostringstream out;
        const auto& t=g.team[seat];
        out<<std::fixed<<std::setprecision(2)<<std::boolalpha
           <<"{\"ticks\":"<<g.ticks<<",\"winner\":"<<g.winner<<",\"reason\":"<<quote(g.result)
           <<",\"time\":"<<g.time<<",\"limit\":"<<g.limitSeconds()<<",\"goal\":"<<g.rules.points
           <<",\"metal\":"<<t.metal<<",\"income\":"<<t.income<<",\"power\":"<<t.load+t.reserved
           <<",\"capacity\":"<<t.cap<<",\"scores\":[";
        for(int s=0;s<g.players;++s)out<<(s?",":"")<<g.team[s].outpostTicks/20.f;
        out<<"],\"posts\":[";
        Comma post,entity,shot,ping;
        for(const auto& b:g.beacons){
            out<<post()<<"{\"x\":"<<b.p.x<<",\"z\":"<<b.p.z<<",\"owner\":"<<b.owner
               <<",\"progress\":"<<b.claim<<",\"captor\":"<<b.claimant
               <<",\"contested\":"<<b.contested<<",\"scoring\":"<<b.scoring()<<'}';
        }
        out<<"],\"units\":[";
        for(const auto& e:g.all)if(e.active()&&(e.side==seat||g.seen(e,seat)==2)){
            out<<entity();
            unit(out,e,seat);
        }
        out<<"],\"plans\":[";
        Comma plan;
        for(const auto& e:g.all)if(e.side==seat&&e.active()&&e.hasBuildOrders())
            for(const auto& o:e.orders)if(o.planned!=MeshCount)
                out<<plan()<<'['<<int(o.planned)<<','<<o.p.x<<','<<o.p.z<<']';
        out<<"],\"pings\":[";
        for(const auto& e:g.all)if(e.active()&&e.side!=seat&&g.seen(e,seat)==1)
            out<<ping()<<'['<<e.p.x<<','<<e.p.z<<']';
        out<<"],\"shots\":[";
        for(const auto& f:g.fx)if(f.time>0&&!f.burst){
            if(f.side!=seat&&!std::any_of(g.all.begin(),g.all.end(),[&](const Entity& e){
                return e.side==f.side&&e.active()&&g.seen(e,seat)==2&&sq(e.p-f.a)<=4;
            }))continue;
            out<<shot()<<'['<<f.a.x<<','<<f.a.z<<','<<f.b.x<<','<<f.b.z<<','<<f.side<<']';
        }
        return out.str()+"]}";
    }

    string order(int seat,const string& op,const vector<int>& a){
        if(g.winner>=0)return fail("Battle complete");
        PartnerRequest request;
        int count=1;
        if((op=="train"||op=="loaded")&&a.size()==3&&a[1]>=0&&a[1]<MeshCount&&
           trainedUnit(Kind(a[1]))&&a[2]>0&&a[2]<=30){
            request.op=(op=="loaded"?200:100)+a[1];
            request.ids={a[0]};
            count=a[2];
        }else if(op=="build"&&a.size()==4&&a[1]>=Mine&&a[1]<=ShieldHub){
            request.op=10+a[1]-Mine;
            request.ids={a[0]};
            request.p={a[2]/100.f,a[3]/100.f};
        }else if((op=="move"||op=="patrol"||op=="hold")&&a.size()>=4){
            request.op=op=="move"?0:op=="patrol"?1:2;
            request.p={a[0]/100.f,a[1]/100.f};
            request.focus=a[2];
            request.ids.assign(a.begin()+3,a.end());
        }else if(op=="follow"&&a.size()>=2&&a[0]>0){
            request.op=partnerFollow;
            request.focus=a[0];
            request.ids.assign(a.begin()+1,a.end());
        }else if(op=="stop"||((op=="upgrade"||op=="cancel")&&a.size()==1)){
            request.op=op=="stop"?3:op=="upgrade"?4:5;
            request.ids=a;
        }else if(op=="stance"&&a.size()>=2&&a[0]>=0&&a[0]<=2){
            request.ids.assign(a.begin()+1,a.end());
        }else return fail("Invalid battle order");
        if(!request.valid(g))return fail("Invalid coordinates or selection");
        for(int id:request.ids){
            auto* e=g.get(id);
            if(!e||e->side!=seat||!e->active())return fail("Select your own active units");
        }
        int accepted=0;
        auto* first=g.get(request.ids.front());
        if(op=="build"&&first->k==Engineer&&dist(first->p,request.p)>16.f){
            // A remote engineer order must neither probe for hidden structures
            // nor claim the site before arrival. Use the game's solo planner.
            if(first->disabledUntil>g.ticks)return fail("Unit not ready");
            Kind k=Kind(a[1]);
            if(auto why=g.checkSite(*first,k,request.p,true);!why.empty())return fail(why);
            if(auto why=g.stamp(*first,{{k,request.p}},true,true,false,true);!why.empty())return fail(why);
            takeCommand(g,*first);
            accepted=1;
        }else if(op=="stance"){
            for(int id:request.ids){
                auto* e=g.get(id);
                if(e->up()&&!e->reboot&&e->disabledUntil<=g.ticks&&e->setStance(Stance(a[0])))++accepted;
            }
            if(!accepted)return fail("No units can take this stance");
        }else{
            for(int i=0;i<count;++i){
                const auto reply=partnerApply(g,request,room,seat);
                if(!reply.accepted){
                    if(!accepted)return fail(reply.feedback);
                    break;
                }
                accepted+=reply.accepted;
            }
        }
        return "{\"ok\":true,\"accepted\":"+std::to_string(accepted)+"}";
    }

    string execute(const string& line){
        std::istringstream input(line);
        int seat;
        string op,word;
        vector<int> a;
        if(!(input>>seat>>op))return fail("Invalid request");
        while(input>>word){
            int v;
            const auto end=word.data()+word.size();
            auto parsed=std::from_chars(word.data(),end,v);
            if(parsed.ec!=std::errc{}||parsed.ptr!=end||a.size()>=131)return fail("Invalid arguments");
            a.push_back(v);
        }
        if(seat==-1&&op=="init")return init(a);
        if(!humans)return fail("Battle not ready");
        if(seat==-1&&op=="step"&&a.size()==1&&a[0]>0&&a[0]<=20){
            for(int i=0;i<a[0]&&g.winner<0;++i)g.step();
            return status();
        }
        if(seat<0||seat>=humans)return fail("Invalid commander");
        if(op=="state"&&a.empty())return state(seat);
        if(op=="map"&&a.empty())return map;
        if(op=="catalog"&&a.empty())return catalog();
        return order(seat,op,a);
    }
};
}

#ifdef __wasi__
// One reactor instance per match. The host writes a NUL-terminated command
// into input() and copies the JSON returned by run() before the next call.
static Battle battle;
static char commandBuffer[8192];
static std::string response;
extern "C" char* input(){return commandBuffer;}
extern "C" char* run(){
    const auto end=std::find(commandBuffer,commandBuffer+sizeof(commandBuffer),'\0');
    response=end==commandBuffer+sizeof(commandBuffer)?fail("Invalid request"):
        battle.execute(std::string(commandBuffer,end));
    return response.data();
}
#else
int main(){
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    Battle battle;
    for(std::string line;std::getline(std::cin,line);)
        std::cout<<(line.size()>4096?fail("Invalid request"):battle.execute(line))<<'\n'<<std::flush;
}
#endif
