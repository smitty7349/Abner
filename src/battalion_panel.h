#pragma once
#include "battalion.h"
#include "field_settings.h"
#include <iomanip>

namespace riven {
enum BattalionAction {
    BattalionOpen=7100,BattalionClose,BattalionRename,BattalionCopy,BattalionSample,
    BattalionApply,BattalionSave,BattalionLoad,BattalionStop,BattalionReset,
    BattalionSlot=7110,BattalionPage=7120,BattalionRule=7125,BattalionRoute=7130,
    BattalionLower=7135,BattalionRaise,BattalionSpend,BattalionProtect,BattalionRank=7140,
    BattalionDecrease=7150,BattalionIncrease=7174,BattalionEnd=7200
};
struct BattalionPanel {
    bool open=false,renaming=false;
    int slot=1,page=0;
    BattalionPlan draft;
    string edit,note;
};
inline std::wstring battalionFile(int profile,int slot){
    return L"battalion-"+std::to_wstring(profile+1)+L"-"+std::to_wstring(slot)+L".txt";
}
inline bool saveBattalionPlan(int profile,int slot,const BattalionPlan& b){
    if(profile<0||profile>2||slot<1||slot>9||!b.valid())return false;
    std::ostringstream out;
    out<<"ABNER_BATTALION 1\n"<<b.name<<'\n'<<int(b.rule)<<' '<<b.patrol<<' '<<b.withdraw<<' '<<b.reserve<<' '<<b.priority;
    for(auto k:battalionMenu)out<<' '<<b.goal[k];
    out<<'\n';
    return out&&FieldSettings::write(battalionFile(profile,slot).c_str(),out.str());
}
inline bool loadBattalionPlan(int profile,int slot,BattalionPlan& plan){
    if(profile<0||profile>2||slot<1||slot>9)return false;
    try{
        auto dir=FieldSettings::folder();
        if(dir.empty())return false;
        auto path=dir/battalionFile(profile,slot);
        std::error_code ec;
        if(std::filesystem::file_size(path,ec)>1024||ec)return false;
        std::ifstream in(path);
        string format;
        int rule;
        BattalionPlan b;
        if(!std::getline(in,format)||format!="ABNER_BATTALION 1"||!std::getline(in,b.name)||
           !(in>>rule>>b.patrol>>b.withdraw>>b.reserve>>b.priority))return false;
        b.rule=Engagement(rule);
        for(auto k:battalionMenu)if(!(in>>b.goal[k]))return false;
        if(!b.valid()||!(in>>std::ws).eof())return false;
        plan=std::move(b);
        return true;
    }catch(...){return false;}
}
}
