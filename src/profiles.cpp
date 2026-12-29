#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "profiles.h"
#include "commander.h"
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>

namespace riven {
Profiles::Profiles(){
    for(size_t i=0;i<slots.size();++i)slots[i].name="Player "+std::to_string(i+1);
}

static bool openingKind(int k){
    return k==Engineer||(k>=Mine&&k<=ShieldHub);
}
static bool productionKind(int k){
    return k>=0&&k<MeshCount&&k!=Engineer&&trainedUnit(Kind(k));
}
static bool tierGoal(int k,int tier){
    return k>=HQ&&k<=ShieldHub&&(tier==2||tier==3);
}
static bool validHabits(const OpeningHabits& h){
    if(h.ore<0||h.ore>2||h.stance< -1||h.stance>2||h.rally<0||h.rally>2)return false;
    if(h.additions.size()>maxOpening||h.production.size()>maxOpening||h.upgrades.size()>maxOpening)return false;
    return std::all_of(h.additions.begin(),h.additions.end(),openingKind)&&
        std::all_of(h.production.begin(),h.production.end(),productionKind)&&
        std::all_of(h.upgrades.begin(),h.upgrades.end(),[](TierGoal goal){return tierGoal(goal.kind,goal.tier);});
}
static bool validProfiles(const Profiles& data){
    if(data.active<0||data.active>=int(data.slots.size()))return false;
    auto valid=[](const vector<Kind>& plan){
        return !plan.empty()&&plan.size()<=maxOpening&&std::all_of(plan.begin(),plan.end(),openingKind);
    };
    auto validOpening=[&](const OpeningProfile& p){
        if(p.engineers<1||p.engineers>6||p.extractors<1||p.extractors>16||p.reactors<1||p.reactors>50)return false;
        if(p.layout<0||p.layout>4)return false;
        if((p.useLearned||!p.learned.empty())&&!valid(p.learned))return false;
        if((p.useSteps||!p.steps.empty())&&(!valid(p.steps)||p.steps.front()!=Engineer))return false;
        if(p.history.size()>maxOpeningHistory||!std::all_of(p.history.begin(),p.history.end(),valid))return false;
        return validHabits(p.habits);
    };
    for(size_t slot=0;slot<data.slots.size();++slot){
        auto& p=data.slots[slot];
        if(p.name.size()>18||p.name.find_first_not_of(' ')==string::npos||
            p.name.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 _-.")!=string::npos)return false;
        if(!validOpening(p)||!validRules(MatchMode::Frontier,p.colossal))return false;
        for(auto& plan:data.byMode[slot])if(plan&&!validOpening(*plan))return false;
        for(size_t i=0;i<p.matches.size();++i)
            if(!validRules(MatchMode(i),p.matches[i]))return false;
    }
    return true;
}

void Profiles::write(std::ostream& out)const{
    if(!validProfiles(*this)){out.setstate(std::ios::failbit);return;}
    auto writePlan=[&](const vector<Kind>& plan){
        out<<plan.size();
        for(Kind k:plan)out<<' '<<int(k);
        out<<'\n';
    };
    int overrides=0;
    for(auto& row:byMode)for(auto& item:row)if(item)++overrides;
    bool giant=std::any_of(slots.begin(),slots.end(),[](const auto& slot){
        const auto& r=slot.colossal;
        return r.minutes!=colossalDefaults.minutes||r.points!=colossalDefaults.points||r.metal!=colossalDefaults.metal||
               r.pace!=colossalDefaults.pace||r.outposts!=colossalDefaults.outposts;
    });
    bool extended=giant||overrides||std::any_of(slots.begin(),slots.end(),[](auto& p){return !p.steps.empty();});
    auto writeOpening=[&](const OpeningProfile& p,bool shared){
        out<<p.engineers<<' '<<p.extractors<<' '<<p.reactors<<' '<<p.layout<<' '
           <<int(p.useLearned)<<' '<<int(p.autoStart)<<' '<<int(p.remember)<<' '<<p.history.size()<<'\n';
        writePlan(p.learned);
        for(auto& sample:p.history)writePlan(sample);
        if(shared)for(auto& r:p.matches)
            out<<r.minutes<<' '<<r.points<<' '<<r.recovery<<' '<<r.metal<<' '<<r.pace<<' '<<r.outposts<<'\n';
        if(shared&&giant){
            const auto& r=p.colossal;
            out<<r.minutes<<' '<<r.points<<' '<<r.metal<<' '<<r.pace<<' '<<r.outposts<<'\n';
        }
        auto& h=p.habits;
        out<<int(p.useHabits)<<' '<<int(p.starter)<<' '<<h.ore<<' '<<h.stance<<' '<<h.rally<<'\n';
        writePlan(h.additions);
        writePlan(h.production);
        out<<h.upgrades.size();
        for(auto goal:h.upgrades)out<<' '<<int(goal.kind)<<' '<<goal.tier;
        out<<'\n';
        if(extended){out<<int(p.useSteps)<<' ';writePlan(p.steps);}
    };
    out<<"ABNER_PROFILES "<<(giant?6:extended?5:4)<<' '<<active<<'\n';
    for(auto& p:slots){
        out<<'"'<<p.name<<"\" ";
        writeOpening(p,true);
    }
    if(extended){
        out<<overrides<<'\n';
        for(size_t slot=0;slot<byMode.size();++slot)for(size_t mode=0;mode<byMode[slot].size();++mode){
            if(!byMode[slot][mode])continue;
            out<<slot<<' '<<mode<<'\n';
            writeOpening(*byMode[slot][mode],false);
        }
    }
}

bool Profiles::read(std::istream& in){
    Profiles parsed;
    string header;
    int version;
    if(!(in>>std::setw(32)>>header>>version>>parsed.active)||header!="ABNER_PROFILES"||
       version<1||version>6)return false;
    auto readPlan=[&](vector<Kind>& plan,bool (*allowed)(int)=openingKind){
        int count;
        if(!(in>>count)||count<0||count>maxOpening)return false;
        for(int i=0;i<count;++i){
            int k;
            if(!(in>>k)||!allowed(k))return false;
            plan.push_back(Kind(k));
        }
        return true;
    };
    auto readOpening=[&](OpeningProfile& p,bool shared){
        int samples;
        if(!(in>>p.engineers>>p.extractors>>p.reactors>>p.layout>>p.useLearned>>p.autoStart>>p.remember>>samples)||
            samples<0||samples>maxOpeningHistory||!readPlan(p.learned))return false;
        p.history.resize(samples);
        for(auto& sample:p.history)if(!readPlan(sample))return false;
        // Version 1 predates match settings. Versions 1 and 2 retain five outposts.
        if(shared&&version>=2)for(auto& r:p.matches){
            if(!(in>>r.minutes>>r.points>>r.recovery>>r.metal>>r.pace))return false;
            if(version>=3&&!(in>>r.outposts))return false;
        }
        if(shared&&version>=6){
            auto& r=p.colossal;
            if(!(in>>r.minutes>>r.points>>r.metal>>r.pace>>r.outposts))return false;
        }
        // Earlier saves have no assisted orders and keep one-click setup off.
        if(version>=4){
            auto& h=p.habits;
            int count;
            if(!(in>>p.useHabits>>p.starter>>h.ore>>h.stance>>h.rally)||
                !readPlan(h.additions)||!readPlan(h.production,productionKind)||
                !(in>>count)||count<0||count>maxOpening)return false;
            for(int i=0;i<count;++i){
                int k,tier;
                if(!(in>>k>>tier)||!tierGoal(k,tier))return false;
                h.upgrades.push_back({Kind(k),tier});
            }
        }
        if(version>=5&&(!(in>>p.useSteps)||!readPlan(p.steps)))return false;
        return true;
    };
    for(auto& p:parsed.slots){
        char name[19];
        in>>std::ws;
        if(in.get()!='"'||!in.getline(name,sizeof(name),'"'))return false;
        p.name.assign(name,size_t(in.gcount()-1)); // Exclude the closing quote.
        if(!readOpening(p,true))return false;
    }
    if(version>=5){
        int count;
        if(!(in>>count)||count<0||count>int(parsed.byMode.size()*parsed.byMode[0].size()))return false;
        for(int i=0;i<count;++i){
            int slot,mode;
            if(!(in>>slot>>mode)||size_t(slot)>=parsed.byMode.size()||size_t(mode)>=parsed.byMode[slot].size())return false;
            auto& item=parsed.byMode[slot][mode];
            if(item)return false;
            auto& p=item.emplace();
            p.name=parsed.slots[slot].name;p.matches=parsed.slots[slot].matches;
            if(!readOpening(p,false))return false;
        }
    }
    in>>std::ws;
    if(in.bad()||!in.eof()||!validProfiles(parsed))return false;
    *this=std::move(parsed);
    return true;
}

namespace fs=std::filesystem;
static fs::path profileFile(const wchar_t* name=L"profiles.txt"){
    std::wstring folder(32768,L'\0');
    DWORD length=GetEnvironmentVariableW(L"LOCALAPPDATA",folder.data(),DWORD(folder.size()));
    if(!length||length>=folder.size())return {};
    folder.resize(length);
    fs::path root(folder);
    if(!root.is_absolute())return {};
    return root/L"Abner"/name;
}

template<class T>
static bool readLocal(T& dest,const fs::path& path,size_t limit=16384){
    if(path.empty())return false;
    std::error_code error;
    if(fs::file_size(path,error)>limit||error)return false;
    std::ifstream file(path,std::ios::binary);
    return file&&dest.read(file);
}

template<class T>
static bool writeLocal(const T& src,const fs::path& path){
    std::ostringstream out;
    src.write(out);
    if(!out||path.empty())return false;
    auto data=out.str();
    std::error_code error;
    fs::create_directories(path.parent_path(),error);
    if(error)return false;
    // Keep the last good profile library until the complete replacement is on disk.
    auto temp=path;
    temp+=L"."+std::to_wstring(GetCurrentProcessId())+L"."+std::to_wstring(GetTickCount64())+L".tmp";
    HANDLE file=CreateFileW(temp.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(file==INVALID_HANDLE_VALUE)return false;
    DWORD written=0;
    bool ok=WriteFile(file,data.data(),DWORD(data.size()),&written,nullptr)&&
            written==data.size()&&FlushFileBuffers(file);
    if(!CloseHandle(file))ok=false;
    if(ok&&MoveFileExW(temp.c_str(),path.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))return true;
    DeleteFileW(temp.c_str());
    return false;
}
static fs::path careerFile(int slot){
    return profileFile((L"career-"+std::to_wstring(slot+1)+L".txt").c_str());
}
bool Commander::load(int slot,const Logbook& old){
    auto file=careerFile(slot);std::error_code error;
    if(file.empty())return false;
    if(!fs::exists(file,error)){
        if(error)return false;
        *this=Commander{};
        xp=min(100000000,old.played*100+old.wins*150+old.stars()*200);
        return true;
    }
    if(!readLocal(*this,file,4u<<20))return false;
    std::ostringstream data;write(data);lastSaved=data.str();return true;
}
bool Commander::save(int slot){
    Commander current;
    if(!current.load(slot,{})||lastSaved!=current.lastSaved||!writeLocal(*this,careerFile(slot)))return false;
    std::ostringstream data;write(data);lastSaved=data.str();return true;
}
// Three defaults and 18 overrides can together exceed the old 16 KiB bound.
bool Profiles::load(){return readLocal(*this,profileFile(),96u<<10);}
bool Profiles::save()const{return writeLocal(*this,profileFile());}
bool Preferences::load(){
    auto file=profileFile(L"breakwater.txt");
    if(file.empty())return false;
    std::error_code error;
    if(!fs::exists(file,error))return !error;
    if(!readLocal(*this,file))return false;
    std::ostringstream data;write(data);lastSaved=data.str();
    return true;
}
bool Preferences::save(){
    // Leave damaged or newer records alone. Another instance may have
    // advanced the campaign since this one opened the logbook.
    Preferences current;
    if(!current.load()||current.lastSaved!=lastSaved)return false;
    if(!writeLocal(*this,profileFile(L"breakwater.txt")))return false;
    std::ostringstream data;write(data);lastSaved=data.str();
    return true;
}

void Preferences::write(std::ostream& out)const{
    out<<"ABNER_LOG 3 "<<music<<' '<<effects<<' '<<pan<<' '<<edge<<' '
       <<reduced<<' '<<fullscreen<<' '<<muted<<' '<<assist<<'\n';
    for(auto& page:books){
        out<<page.played<<' '<<page.wins;
        for(size_t i=0;i<operations.size();++i)out<<' '<<page.awards[i]<<' '<<page.bestLevel[i];
        out<<'\n';
    }
}
bool Preferences::read(std::istream& in){
    Preferences p;
    string magic;int version;
    if(!(in>>std::setw(16)>>magic>>version>>p.music>>p.effects>>p.pan>>p.edge>>p.reduced>>p.fullscreen>>p.muted>>p.assist)
       ||magic!="ABNER_LOG"||version<1||version>3||p.music<0||p.music>100||p.effects<0||p.effects>100||p.pan<50||p.pan>200)return false;
    // The original three profiles have six pairs each. Read each row at
    // its saved width so later profiles stay aligned when new missions open.
    int entries=version==1?6:version==2?10:operationCount;
    for(auto& page:p.books){
        if(!(in>>page.played>>page.wins)||page.played>999999||page.wins<0||page.wins>page.played)return false;
        for(int i=0;i<entries;++i){
            int mask,level;
            if(!(in>>mask>>level)||mask<0||mask>7||level<0||level>3)return false;
            if(mask?(!(mask&1)||!level||!page.open(i)):level!=0)return false;
            page.awards[i]=mask;page.bestLevel[i]=level;
        }
        if(std::count_if(page.awards.begin(),page.awards.end(),[](int mask){return mask!=0;})>page.wins)return false;
    }
    in>>std::ws;
    if(in.bad()||!in.eof())return false;
    *this=p;return true;
}
}
