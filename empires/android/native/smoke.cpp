// Standalone host test. Build with engine.cpp and the four EMPIRES_HEADLESS sources.
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "engine.h"
#include <cassert>
#include <chrono>
#include <filesystem>
#include <iostream>
#include <string>

int main(){
    using namespace empire;
    namespace fs=std::filesystem;
    const auto stamp=std::chrono::steady_clock::now().time_since_epoch().count();
    auto file=fs::temp_directory_path()/("empires-mobile-"+std::to_string(stamp)+".sav");
    mobile::Engine game;
    auto call=[&](const std::string& op,int a=0,int b=0,int c=0,int d=0,int e=0){
        return game.request(op,a,b,c,d,e,file.u8string());
    };
    auto ok=[](const std::string& result){
        assert(result.size()>1&&result.front()=='{'&&result.back()=='}');
        if(result.find("\"error\"")!=std::string::npos)std::cerr<<result<<std::endl;
        assert(result.find("\"error\"")==std::string::npos);
    };
    auto failure=[](const std::string& result){
        assert(result.find("\"error\"")!=std::string::npos);
    };
    failure(call("state"));
    failure(call("resume"));
    failure(call("new",MapSizes,0,2,1));
    for(int size=0;size<MapSizes;++size){
        ok(call("new",size,size%3,4,1,size==3));
        World saved;
        assert(load(saved,file.wstring())&&saved.uncharted&&saved.sizeIndex()==size&&saved.humans==1);
        int s=saved.first;
        auto state=call("state");
        ok(state);
        assert(state.find("\"cols\":"+std::to_string(saved.cols)+",")!=std::string::npos);
        auto relations=call("diplomacy");
        auto goals=call("victory");
        for(int i=0;i<saved.players;++i)if(!saved.ally(s,i)){
            assert(state.find("\"i\":"+std::to_string(saved.home(i))+",")==std::string::npos);
            assert(relations.find(nations[i])==std::string::npos);
            assert(goals.find("\"label\":\""+std::string(nations[i])+"\"")==std::string::npos);
            failure(call("inspect",saved.home(i)));
            failure(call("act",i,0,DeclareWar));
        }
        int city=capital(saved,s);
        for(auto op:{"inspect","build","train","cities","study","units","diplomacy","policy","victory"}){
            auto menu=call(op,city);
            ok(menu);assert(menu.find("\"items\":[")!=std::string::npos);
        }
        ok(call("resume"));
        assert(state==call("state"));
    }
    World fixture;
    start(fixture,51703,0,4,1,false,1,1,true);
    const int home=fixture.home(0);
    notify(fixture,0,"A \"quote\" and \\ backslash\n");
    assert(save(fixture,file.wstring()));
    ok(call("resume"));
    assert(call("state").find(R"(A \"quote\" and \\ backslash\u000a)")!=std::string::npos);
    ok(call("enqueue",home,Farm));
    ok(call("enqueue",home,Workers));
    ok(call("cancel",home,1));
    ok(call("tech",Writing));
    ok(call("cancelTech",1));
    ok(call("workers",home));
    ok(call("allWorkers"));
    ok(call("fortify",home));
    ok(call("fortify",home));
    int next=fixture.nearTiles(home).front();
    ok(call("move",home,next,Scout));
    ok(call("act",home,next,MoveWorker,-1));
    failure(call("act",home,0,999,-1));
    failure(call("move",home,-1,-1));
    failure(call("enqueue",home,Projects));
    ok(call("save"));
    auto state=call("state");
    ok(call("resume"));
    assert(state==call("state"));
    ok(call("end"));
    assert(call("state").find("\"round\":2,")!=std::string::npos);
    // A visible rival field has to confirm hostilities before the order is spent.
    auto& target=fixture.tiles[next];
    target.owner=1;target.district=-1;target.army=1;
    sight(fixture);
    assert(save(fixture,file.wstring()));
    ok(call("resume"));state=call("state");
    auto attack=call("move",home,next,-1);
    assert(attack.find("\"confirm\"")!=std::string::npos);
    assert(call("state")==state);
    // Keep this synthetic pre-battle position for device handoff tests.
    assert(save(fixture,L"build/mobile/assault.sav"));
    {
        assert(attack.find("\"mission\"")!=std::string::npos);
        failure(call("move",home,next,-1,0,2));
        assert(call("state")==state);
        ok(call("move",home,next,-1,0,(1<<15)|(1<<14)|(90<<7)|55));
        assert(call("state").find("Press E")==std::string::npos);
        ok(call("save"));
        World result;
        assert(load(result,file.wstring())&&result.tiles[next].owner==0&&result.links[0][1].war);
        assert(save(fixture,file.wstring()));
        ok(call("resume"));
    }
    ok(call("move",home,next,-1,0,1));
    ok(call("save"));
    assert(load(fixture,file.wstring())&&fixture.links[0][1].war);
    fs::remove(file);
    std::cout<<"Android adapter passed map sizes, hidden starts, orders, menus, queues, AI, saves and attack confirmation.\n";
}
