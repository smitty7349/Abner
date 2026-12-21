// Offline only. No audio device is opened by these checks.
#include "soundtrack.h"
#include <cassert>
#include <chrono>
#include <cstdio>
#include <memory>
#include <vector>

namespace {
using namespace riven::score;
using Samples=std::vector<int16_t>;

double energy(const Samples& x){
    double power=0;
    for(double v:x)power+=v*v;
    return std::sqrt(power/x.size());
}

Samples section(Levels settings,unsigned cues=0,int frames=rate*3){
    auto mixer=std::make_unique<Mixer>();
    Samples result(frames*2);
    mixer->render(result.data(),frames,settings,cues);
    return result;
}

void checkControls(){
    riven::Soundtrack disabled;
    disabled.update(true,false,0,0,0);
    disabled.cue(riven::Soundtrack::Deploy);
    Levels fxOnly{false,false,1,0,80};
    assert(!energy(section(fxOnly)));
    for(int cue=0;cue<CueCount;++cue)
        assert(energy(section(fxOnly,1u<<cue,rate/3))>40);
    Levels theme{true,false,0,50,0};
    auto music=section(theme);
    assert(music==section(theme,~0u));
    auto normal=energy(music);
    theme.music=25;
    assert(std::abs(energy(section(theme))/normal-.5)<.001);
    theme.music=50;theme.paused=true;
    assert(energy(section(theme))<normal*.5);
    auto action=section({false,false,1,50,0});
    assert(action!=music&&action!=section({false,false,0,50,0}));
    assert(energy(section(fxOnly,1u<<Impact))<energy(section(fxOnly,(1u<<Impact)|(1u<<Victory))));
    // A long event that was playing before focus loss should never resume.
    auto mixer=std::make_unique<Mixer>();
    Samples block(768*2);
    mixer->render(block.data(),768,fxOnly,1u<<Victory);
    for(int n=0;n<10;++n)mixer->render(block.data(),768,{true,false,0,0,0},0);
    mixer->render(block.data(),768,fxOnly,0);
    assert(!energy(block));
}

void checkContinuity(){
    auto mixer=std::make_unique<Mixer>();
    Samples oneBlock(768*2);
    int peak=0,prior=0,maxJump=0;
    bool stereo=false;
    auto start=std::chrono::steady_clock::now();
    // Cross the loop point and switch scenes part way through the score.
    for(int n=0;n<10100;++n){
        mixer->render(oneBlock.data(),768,{n<1500,n>=2000&&n<2300,n<4800?.3f:1.f,100,100},n%179==0?~0u:0u);
        assert(energy(oneBlock)>8);
        for(size_t i=0;i<oneBlock.size();i+=2){
            stereo|=oneBlock[i]!=oneBlock[i+1];
            peak=std::max(peak,std::abs(int(oneBlock[i])));
            if(n%179>160)maxJump=std::max(maxJump,std::abs(oneBlock[i]-prior));
            prior=oneBlock[i];
        }
    }
    assert(stereo&&peak<32500&&maxJump<7200);
    mixer->render(oneBlock.data(),768,{true,false,0,0,0},0);
    for(int i=0;i<10;++i)mixer->render(oneBlock.data(),768,{true,false,0,0,0},0);
    assert(!energy(oneBlock));
    std::chrono::duration<double> elapsed=std::chrono::steady_clock::now()-start;
    std::printf("Audio checks passed. 161.6 s rendered in %.3f s, peak %d/32767, largest music step %d.\n",
                elapsed.count(),peak,maxJump);
}
}
int main(){
    checkControls();
    checkContinuity();
}
