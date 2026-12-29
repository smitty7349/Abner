// Local full-state replay. Never transmit this file to a teammate. The host
// sends a much smaller view filtered by the player's current intelligence.
static std::filesystem::path filmPath(int profile,int scenario){
    if(profile<0||profile>2||scenario<0||scenario>3)return {};
    wchar_t root[32768];
    auto n=GetEnvironmentVariableW(L"LOCALAPPDATA",root,DWORD(std::size(root)));
    if(!n||n>=std::size(root)||!std::filesystem::path(root).is_absolute())return {};
    string suffix=scenario?"-operation-"+std::to_string(scenario):"-last";
    return std::filesystem::path(root)/"Abner"/("battle-"+std::to_string(profile+1)+suffix+".ab3");
}
bool BattleFilm::save(int profile,int scenario,const string& meta)const{
    if(frames.empty()||profile!=slot||meta.size()>256||limited)return false;
    try{
        auto dest=filmPath(profile,scenario);
        if(dest.empty())return false;
        std::filesystem::create_directories(dest.parent_path());
        auto temp=dest;temp+=L"."+std::to_wstring(GetCurrentProcessId())+L".new";
        std::ofstream out(temp,std::ios::binary|std::ios::trunc);
        out<<ABNER_BUILD<<'\n'<<meta<<'\n'<<frames.size()<<'\n';
        out.write(reinterpret_cast<const char*>(&density),sizeof(density));
        for(auto& k:frames){
            out<<k.tick<<' '<<k.losses<<' '<<k.bytes.size();
            for(auto& ids:k.groups){
                out<<' '<<ids.size();
                for(int id:ids)out<<' '<<id;
            }
            out<<'\n';out.write(k.bytes.data(),k.bytes.size());
        }
        out.close();
        if(out&&MoveFileExW(temp.c_str(),dest.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))return true;
        DeleteFileW(temp.c_str());
    }catch(...){}
    return false;
}
bool BattleFilm::read(int profile,int scenario,string* meta){
    try{
        auto path=filmPath(profile,scenario);
        if(path.empty()||!std::filesystem::exists(path)||std::filesystem::file_size(path)>cap+(64u<<20))return false;
        std::ifstream in(path,std::ios::binary);
        char label[128]{},config[257]{};
        in.getline(label,sizeof label);in.getline(config,sizeof config);
        int count=0;
        if(!in||string(label)!=ABNER_BUILD||!(in>>count)||count<1||count>(scenario?1:20000))return false;
        BattleFilm loaded;loaded.slot=profile;
        if(in.get()!='\n'||!in.read(reinterpret_cast<char*>(&loaded.density),sizeof(loaded.density)))return false;
        for(int i=0;i<count;++i){
            Key k;int n;
            if(!(in>>k.tick>>k.losses>>n)||k.tick<0||k.tick>10000000||
               (i&&k.tick<=loaded.end())||k.losses<0||n<8||n>(33<<20)||(loaded.bytes+=n)>cap)return false;
            for(auto& ids:k.groups){
                int m;
                if(!(in>>m)||m<0||m>32768)return false;
                ids.resize(m);
                for(int& id:ids)if(!(in>>id)||id<1||id>100000000)return false;
            }
            k.bytes.resize(n);
            if(in.get()!='\n'||!in.read(k.bytes.data(),n))return false;
            loaded.frames.push_back(std::move(k));
        }
        if(in.peek()!=EOF)return false;
        if(meta)*meta=config;
        *this=std::move(loaded);return true;
    }catch(...){return false;}
}
