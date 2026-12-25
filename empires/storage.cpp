#include "world.h"
#include <windows.h>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>
namespace empire {
namespace {
constexpr std::size_t maxSaveBytes=200000;
std::string serialize(const World& w){
    std::ostringstream s;
    s<<w.seed<<' '<<w.climate<<' '<<w.players<<' '<<w.humans<<' '<<w.difficulty<<' '<<w.round<<' '<<w.active<<' '<<w.ap<<' '<<w.winner<<' '<<w.ending<<' '<<w.teams<<' '<<w.first<<' '<<w.rng<<' '<<w.cols<<' '<<w.rows<<'\n';
    for(auto& c:w.civ)s<<c.money<<' '<<c.ore<<' '<<c.culture<<' '<<c.favor<<' '<<c.research<<' '<<c.studied<<' '<<c.tech<<' '<<c.govt<<' '<<c.faith<<' '<<c.tax<<' '<<c.stage<<' '<<c.era<<' '<<c.focus<<'\n';
    for(auto& row:w.links)for(auto& l:row)s<<l.trade<<' '<<l.peace<<' '<<l.embargo<<' '<<l.intel<<' '<<l.opinion<<' '<<l.offer<<'\n';
    for(auto& t:w.tiles){
        s<<t.terrain<<' '<<t.resource<<' '<<t.owner<<' '<<t.army<<' '<<t.pop<<' '<<t.governor<<' '<<t.jobs<<' '<<t.mined<<' '<<t.food<<' '<<t.works<<' '<<t.project<<' '<<t.built<<' '<<t.loyalty<<' '<<t.name<<' '<<t.damage<<' '<<t.veteran<<' '<<t.seen<<' '<<t.disaster<<' '<<t.influence<<' '<<t.pressure;
        for(int n:t.specialists)s<<' '<<n;
        s<<' '<<t.workers<<' '<<t.improvement<<' '<<t.ready<<' '<<t.paved<<' '<<t.camp;
        for(int p:t.pending)s<<' '<<p;
        s<<'\n';
    }
    for(auto& entries:w.log){
        s<<entries.size()<<'\n';
        for(auto& text:entries)s<<std::quoted(text)<<'\n';
    }
    return s.str();
}
uint32_t checksum(const std::string& body){
    uint32_t h=2166136261u;
    for(unsigned char c:body)h=(h^c)*16777619u;
    return h;
}
bool valid(std::istream& s,World& w,int version){
    const bool legacy=version==1;
    auto in=[](int n,int hi,int lo=0){return n>=lo&&n<=hi;};
    if(!(s>>w.seed>>w.climate>>w.players>>w.humans>>w.difficulty>>w.round>>w.active>>w.ap>>w.winner>>w.ending>>w.teams>>w.first>>w.rng)||
       w.seed<=0||!w.rng||!in(w.climate,2)||!in(w.players,4,2)||!in(w.humans,w.players,1)||!in(w.difficulty,2)||!in(w.round,Limit,1)||
       !in(w.active,w.players-1)||!in(w.first,w.players-1)||!in(w.ap,6)||!in(w.winner,w.players-1,-1)||!in(w.ending,Legacy,-1)||((w.ending<0)!=(w.winner<0))||(w.teams&&w.players!=4))return false;
    if(!legacy){
        if(!(s>>w.cols>>w.rows))return false;
        bool layout=false;
        for(int n=0;n<3;++n)layout|=w.cols==widths[n]&&w.rows==heights[n];
        if(!layout)return false;
    }
    for(auto& c:w.civ){
        if(!(s>>c.money>>c.ore>>c.culture>>c.favor>>c.research>>c.studied>>c.tech>>c.govt>>c.faith>>c.tax>>c.stage>>c.era>>c.focus)||
           !in(c.money,10000000)||!in(c.ore,1000000)||!in(c.culture,1000000)||!in(c.favor,100000)||!in(c.research,TechCount-1,-1)||
           !in(c.studied,1000000)||!in(c.tech,(1<<TechCount)-1)||!in(c.govt,3)||!in(c.faith,3)||!in(c.tax,2)||!in(c.stage,3)||!in(c.era,5)||!in(c.focus,5))return false;
    }
    for(auto& row:w.links)for(auto& l:row){
        if(!(s>>l.trade>>l.peace>>l.embargo>>l.intel>>l.opinion>>l.offer)||!in(l.trade,10)||!in(l.peace,8)||!in(l.embargo,6)||!in(l.intel,4)||!in(l.opinion,50,-50)||!in(l.offer,2))return false;
    }
    std::array<bool,Players> hasCamp{};
    for(int i=0;i<N;++i){
        auto& t=w.tiles[i];
        if(legacy&&!w.inside(i)){t.terrain=6;continue;}
        if(!(s>>t.terrain>>t.resource>>t.owner>>t.army>>t.pop>>t.governor>>t.jobs>>t.mined>>t.food>>t.works>>t.project>>t.built>>t.loyalty>>t.name>>t.damage>>t.veteran>>t.seen>>t.disaster>>t.influence>>t.pressure)||
           !in(t.terrain,6)||!in(t.resource,4)||!in(t.owner,w.players-1,-1)||!in(t.army,99)||!in(t.pop,12)||!in(t.jobs,4)||!in(t.mined,42)||!in(t.food,10000)||!in(t.works,workCost(w,Colony))||
           !in(t.project,legacy?Colony:Projects-1)||!in(t.built,(1<<Army)-1)||!in(t.loyalty,100)||!in(t.name,100000)||!in(t.damage,3)||!in(t.veteran,3)||
           !in(t.seen,4095)||!in(t.disaster,3)||!in(t.influence,200)||!in(t.pressure,w.players-1,-1)||
           (t.terrain==6&&(t.owner>=0||t.pop||t.army))||(t.project>=Station&&t.project<=Colony&&(t.owner<0||w.civ[t.owner].stage!=t.project-Station)))return false;
        if(!legacy){
            for(auto& n:t.specialists)if(!(s>>n)||!in(n,t.army))return false;
            if(!(s>>t.workers>>t.improvement>>t.ready)||!in(t.ready,Worker,-1)||
                (t.ready>=0&&(!t.pop||!troops(t,t.ready)))||!in(t.workers,6)||!in(t.improvement,Road)||
                troops(t,Infantry)<0||(t.improvement&&t.pop)||(t.terrain==6&&(t.workers||t.improvement))||
                (!w.inside(i)&&t.terrain!=6))return false;
            // Earlier campaigns only had standalone roads. A second road
            // flag is valid exclusively on fields with an economic project.
            if(version>=3){
                if(!(s>>t.paved>>t.camp)||!in(t.camp,w.players-1,-1))return false;
                for(auto& p:t.pending)if(!(s>>p)||!in(p,Projects-1))return false;
                if(t.paved&&t.improvement!=Crops&&t.improvement!=Quarry&&t.improvement!=Sawmill)return false;
                if(t.camp>=0){
                    if(t.owner!=-1||t.pop||!t.army||t.workers||t.terrain==6)return false;
                    hasCamp[t.camp]=true;
                }
            }
        }
    }
    // Check coastal sites and nation-wide space reservations only once
    // neighboring terrain and all city queues are available.
    if(version>=3&&!validProduction(w))return false;
    // A camp may precede its nation's last city in tile order. Independent
    // garrisons, including rebel cities, have no camp affiliation.
    for(int side=0;side<w.players;++side)if(hasCamp[side]&&!towns(w,side))return false;
    // Old garrisons become infantry. Give each surviving capital a field worker.
    if(legacy)for(int side=0;side<w.players;++side){
        int home=capital(w,side);if(home>=0)w.tiles[home].workers=1;
    }
    for(auto& row:w.log){
        int n=0;if(!(s>>n)||!in(n,48))return false;
        row.resize(n);for(auto& line:row)if(!(s>>std::quoted(line))||line.size()>400)return false;
    }
    return (s>>std::ws).eof()&&towns(w,w.winner>=0?w.winner:w.active)>0;
}
}
bool save(const World& w,const std::wstring& path){
    auto body=serialize(w);auto tmp=path+L".writing";
    auto header="EMPIRES-3 "+std::to_string(checksum(body))+'\n';
    if(header.size()+body.size()>maxSaveBytes)return false;
    std::ofstream out(std::filesystem::path(tmp),std::ios::binary);
    out<<header<<body;
    out.close();
    return out.good()&&MoveFileExW(tmp.c_str(),path.c_str(),MOVEFILE_WRITE_THROUGH|MOVEFILE_REPLACE_EXISTING);
}
bool load(World& target,const std::wstring& path){
    std::ifstream file(std::filesystem::path(path),std::ios::binary|std::ios::ate);
    const std::streamoff size=file.tellg();
    if(!file||size<16||size>std::streamoff(maxSaveBytes))return false;
    file.seekg(0);
    std::string label;uint32_t key=0;
    if(!(file>>label>>key)||file.get()!='\n')return false;
    const int version=label=="EMPIRES-1"?1:label=="EMPIRES-2"?2:label=="EMPIRES-3"?3:0;
    if(!version)return false;
    const std::streamoff offset=file.tellg();
    if(offset<0||offset>=size)return false;
    std::string body(static_cast<std::size_t>(size-offset),'\0');
    if(!file.read(body.data(),size-offset)||file.peek()!=std::char_traits<char>::eof()||checksum(body)!=key)return false;
    World w;std::istringstream input(body);
    if(!valid(input,w,version))return false;
    target=std::move(w);return true;
}
}
