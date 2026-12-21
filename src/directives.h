#pragma once
#include "world.h"

namespace riven {
struct Game;
struct Entity;

enum class Directive {Free,Hold,Escort,Raid,Reinforce,Joint,Skyfall,Bastion,Convoy};
enum class Reply {Idle,Moving,Station,Building,Funding,Training,Complete,Lost,Depleted,Released,Blocked};
inline constexpr const char* directiveNames[]={
    "Independent","Hold","Escort","Raid","Reinforce","Joint attack","Skyfall","Bastion","Convoy"
};
struct Assignment {
    Directive task=Directive::Free;
    Reply reply=Reply::Idle;
    V point{};
    int beacon=-1,focus=0,issued=0,arrival=0,since=0;
    bool secured=false;
    std::array<int,6> members{};
    bool active()const{return reply>Reply::Idle&&reply<Reply::Complete;}
    bool project()const{return task==Directive::Skyfall||task==Directive::Bastion;}
    bool contains(int id)const{return active()&&std::find(members.begin(),members.end(),id)!=members.end();}
    int count()const{return int(members.size()-std::count(members.begin(),members.end(),0));}
};
struct Directives {
    // -1 chooses an automatic reserve scaled to the shared economy.
    int reserve=-1,power=-1;
    std::array<Assignment,4> orders{};
    bool changed()const{
        return reserve!=-1||power!=-1||std::any_of(orders.begin(),orders.end(),
            [](const auto& order){return order.task!=Directive::Free;});
    }
};
struct AllyBudget {int metal,power;};
AllyBudget allyBudget(const Game& g);
const char* wingStyle(const Game& g,int side,int wing);
string assignWing(Game& g,int wing,Directive task,V point={},int beacon=-1,int focus=0);
string directiveStatus(const Game& g,int wing);
void takeCommand(Game& g,Entity& e);
void updateDirectives(Game& g);

// Same typed, bounded fields in both directions. A saved ID may be a recent
// casualty while the next command decision is still pending.
template<class IO,class G>
bool recordDirectives(IO& io,G& g){
    auto& d=g.directives;
    io(d.reserve,d.power);
    if(d.reserve< -1||d.reserve>10000||d.power< -1||d.power>100)return false;
    for(int w=1;w<int(d.orders.size());++w){
        auto& a=d.orders[w];
        io(a.task,a.reply,a.point,a.beacon,a.focus,a.issued,a.arrival,a.since,a.secured,a.members);
        if(a.task<Directive::Free||a.task>Directive::Convoy||a.reply<Reply::Idle||a.reply>Reply::Blocked||
           (a.task==Directive::Free)!=(a.reply==Reply::Idle)||(w>=g.teamSize()&&a.task!=Directive::Free)||
           a.beacon< -1||a.beacon>=int(g.beacons.size())||a.focus<0||a.focus>g.serial||
           a.issued<0||a.issued>g.ticks||a.arrival<0||a.since<0||a.since>g.ticks||
           a.point.x<0||a.point.z<0||a.point.x>=g.nav.W||a.point.z>=g.nav.H)return false;
        for(auto id:a.members)if(id<0||id>g.serial)return false;
    }
    return !d.changed()||g.teams;
}
}
