#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <mmsystem.h>
#include <atomic>
#include <exception>
#include <thread>
#include "score.h"

namespace riven {
// Render independently of the graphics and simulation rates. The game thread
// publishes settings and cue bits, never references to the active match.
class Soundtrack {
    static constexpr int frames=768;
    static constexpr int blocks=4;
    std::thread worker;
    HANDLE stop=nullptr;
    std::atomic<unsigned> pending{0};
    std::atomic<score::Levels> levels{score::Levels{}};

    void stream(HANDLE ready){
        constexpr int bytes=2*sizeof(int16_t);
        WAVEFORMATEX format{WAVE_FORMAT_PCM,2,score::rate,score::rate*bytes,bytes,16,0};
        HWAVEOUT device=nullptr;
        if(waveOutOpen(&device,WAVE_MAPPER,&format,reinterpret_cast<DWORD_PTR>(ready),0,CALLBACK_EVENT)!=MMSYSERR_NOERROR)
            return;
        WAVEHDR buffers[blocks]{};
        int16_t samples[blocks][frames*2]{};
        int prepared=0;
        for(;prepared<blocks;++prepared){
            auto& header=buffers[prepared];
            header.lpData=reinterpret_cast<char*>(samples[prepared]);
            header.dwBufferLength=sizeof(samples[prepared]);
            if(waveOutPrepareHeader(device,&header,sizeof(header))!=MMSYSERR_NOERROR)break;
        }
        score::Mixer mixer;
        HANDLE events[]={stop,ready};
        int next=0;
        while(prepared==blocks){
            auto& b=buffers[next];
            if(b.dwFlags&WHDR_INQUEUE){
                // The stop event also wakes a blocked driver wait on shutdown.
                // A stalled output will be closed and reopened on the next try.
                if(WaitForMultipleObjects(2,events,FALSE,1500)!=WAIT_OBJECT_0+1)break;
                continue;
            }
            if(WaitForSingleObject(stop,0)==WAIT_OBJECT_0)break;
            mixer.render(samples[next],frames,levels.load(),pending.exchange(0));
            if(waveOutWrite(device,&b,sizeof(b))!=MMSYSERR_NOERROR)break;
            next=(next+1)%blocks;
        }
        waveOutReset(device);
        for(int i=0;i<prepared;++i)waveOutUnprepareHeader(device,&buffers[i],sizeof(WAVEHDR));
        waveOutClose(device);
    }

    void run(){
        HANDLE ready=CreateEventW(nullptr,FALSE,FALSE,nullptr);
        if(!ready)return;
        do{
            stream(ready);
            if(WaitForSingleObject(stop,5000)!=WAIT_TIMEOUT)break;
            // Drop old alerts before retrying a disconnected audio device.
            pending.store(0);
        }while(true);
        CloseHandle(ready);
    }
public:
    enum {Captured=score::Captured,Objective=score::Objective,Victory=score::Victory,
          Defeat=score::Defeat,Lost=score::Lost,Deploy=score::Deploy};
    ~Soundtrack(){
        if(worker.joinable()){
            SetEvent(stop);
            worker.join();
        }
        if(stop)CloseHandle(stop);
    }
    void update(bool menu,bool paused,float intensity,int musicPercent,int effectsPercent){
        levels.store({menu,paused,std::clamp(intensity,0.f,1.f),std::clamp(musicPercent,0,100),
                      std::clamp(effectsPercent,0,100)});
        if(stop||(musicPercent<=0&&effectsPercent<=0))return;
        stop=CreateEventW(nullptr,TRUE,FALSE,nullptr);
        if(stop){
            try{worker=std::thread(&Soundtrack::run,this);}
            catch(const std::exception&){/* The game remains playable without sound. */}
        }
    }
    void cue(int index){
        if(worker.joinable()&&index>=0&&index<score::CueCount&&levels.load().effects>0)
            pending.fetch_or(1u<<index);
    }
};
}
