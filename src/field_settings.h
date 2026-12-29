#pragma once
#include <filesystem>
#include <fstream>
#include <array>
#include <algorithm>
#include <sstream>
#include <string>
#include <windows.h>

namespace riven {
enum FieldAction {QualitySetting=6650,ContrastSetting,EditControls,DefaultControls,ExportReport,BindKey=6660};
struct FieldSettings {
    static constexpr int count=16;
    inline static constexpr char defaults[]="BEHZCVUITKLXQRJM";
    inline static constexpr const char* labels[]={"Build","Engineer","Headquarters","Land factory","Naval yard","Airfield",
        "Load passengers","Next idle","Templates","Pulse mine","Pair","Stop","Queue mode","Repeat","Tasks / launch","Whole map"};
    inline static constexpr const char* levels[]={"Performance","Balanced","Cinematic"};
    std::string bindings=defaults;
    int quality=1;
    bool contrast=false;
    int source=-1;
    bool editing=false;
    std::string note;
    int mapKey(int key)const{
        if(key<'A'||key>'Z')return key;
        auto i=bindings.find(char(key));
        return i==std::string::npos?key:int(defaults[i]);
    }
    void swapKey(int index){
        if(index<0||index>=count)return;
        if(source<0){source=index;return;}
        std::swap(bindings[source],bindings[index]);source=-1;
    }
    static std::filesystem::path folder(){
        wchar_t path[MAX_PATH+1];
        DWORD n=GetEnvironmentVariableW(L"LOCALAPPDATA",path,MAX_PATH+1);
        if(!n||n>MAX_PATH||!std::filesystem::path(path).is_absolute())return {};
        return std::filesystem::path(path)/L"Abner";
    }
    void load(){
        auto dir=folder();if(dir.empty())return;
        std::ifstream file(dir/L"controls.txt");
        int level;bool color;std::string layout,format;
        if(file>>format>>level>>color>>layout&&format=="ABNER3"&&level>=0&&level<=2&&layout.size()==count&&
           std::is_permutation(layout.begin(),layout.end(),defaults)){
            quality=level;contrast=color;bindings=layout;
        }
    }
    static bool write(const wchar_t* name,const std::string& content){
        try{
            auto dir=folder();if(dir.empty())return false;
            std::filesystem::create_directories(dir);
            auto file=dir/name,temp=file;temp+=L"."+std::to_wstring(GetCurrentProcessId())+L".tmp";
            std::ofstream out(temp);
            out<<content;out.close();
            if(out&&MoveFileExW(temp.c_str(),file.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))return true;
            DeleteFileW(temp.c_str());
        }catch(...){}
        return false;
    }
    bool save()const{
        return write(L"controls.txt","ABNER3 "+std::to_string(quality)+" "+std::to_string(contrast)+" "+bindings+"\n");
    }
};
}
