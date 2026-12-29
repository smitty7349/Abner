#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace riven::score {
constexpr int rate=48000;
enum Cue {Click,Accept,Reject,Complete,Burst,Impact,Warning,Captured,Objective,Victory,Defeat,Lost,Deploy,CueCount};
struct Levels {
    bool menu=true,paused=false;
    float intensity=0;
    int music=50,effects=80;
};

struct Stereo {
    float l=0,r=0;
};
inline float hz(int note){return 440.f*std::exp2((note-69)/12.f);}

// Each note has its own envelope. New alerts can overlap a long decay without
// interrupting a note, and a burst can never steal a voice from the score.
enum Tone {Pad,Chime,Reed,Bass,Drum,Surf,Hat};
struct Voice {
    Tone tone;
    int age,length;
    float attack,gain,decay,pan,phase,step,glide,filter;
};

struct Bank {
    std::array<Voice,48> voices{};
    size_t count=0;
    uint32_t random=23819;

    void play(Tone tone,float frequency,float duration,float volume,float pan=0,float delay=0){
        if(count==voices.size()||volume<.0001f)return;
        constexpr float rise[]={.45f,.004f,.06f,.009f,.002f,.002f,.002f};
        constexpr float fall[]={.8f,5,2.5f,3,6,5,6};
        voices[count++]={tone,-int(delay*rate),int(duration*rate),1/(rate*rise[tone]),
            volume,std::exp(-fall[tone]/(duration*rate)),pan,0,frequency/rate,
            tone==Drum?frequency*2.8f/rate:0,0};
    }
    Stereo sample(){
        Stereo out;
        for(size_t i=0;i<count;){
            auto& v=voices[i];
            ++v.age;
            if(v.age>=v.length){v=voices[--count];continue;}
            ++i;
            if(v.age<=0)continue;
            float value;
            if(v.tone==Surf||v.tone==Hat){
                random=1664525*random+1013904223;
                float grain=(random>>8)*(1.f/8388608)-1.f;
                v.filter+=(grain-v.filter)*(v.tone==Hat?.5f:.035f);
                value=v.tone==Hat?grain-v.filter:4*v.filter;
            }else{
                float a=v.phase*6.2831853f;
                value=std::sin(a);
                if(v.tone==Pad||v.tone==Reed)value+=.22f*std::sin(a*2)+.09f*std::sin(a*3);
                if(v.tone==Bass)value+=.42f*std::sin(a*2);
                if(v.tone==Chime)value+=.24f*std::sin(a*3)+.14f*std::sin(a*5);
                v.phase+=v.step+v.glide;
                v.glide*=.9987f;
                if(v.phase>=1)v.phase-=1;
            }
            value*=v.gain*std::min({1.f,v.age*v.attack,(v.length-v.age)*.00018f});
            v.gain*=v.decay;
            out.l+=value*(1-v.pan);
            out.r+=value*(1+v.pan);
        }
        return out;
    }
};

class Mixer {
    Bank band,fx;
    // Unequal taps return the glockenspiel across the stereo field.
    std::array<float,22501> left{};
    std::array<float,30011> right{};
    int il=0,ir=0;
    std::array<int,CueCount> cooldown{};
    int step=0,untilNote=0,duck=0;
    float pressure=0,sea=0,musicGain=0,effectsGain=0;

    // "Soundings" / 96 bpm. A four-note call over D minor ninths returns in
    // inversion. The bridge keeps a common top note while the bass descends.
    void scoreStep(){
        constexpr int chords[][5]={
            {38,53,57,60,64},{34,53,57,62,65},{41,53,57,60,64},{36,52,55,60,62},
            {31,50,55,58,65},{33,52,57,60,64},{40,52,55,58,62},{29,48,53,57,64}
        };
        constexpr int route[][8]={
            {0,1,2,3,0,1,4,5},{0,3,1,4,2,3,1,5},{1,5,4,7,6,1,5,5},{0,2,3,4,1,3,0,0}
        };
        constexpr int call[][8]={
            {69,74,76,0,77,0,76,72},{74,0,0,69,65,0,0,0},
            {72,69,0,65,67,0,69,0},{67,0,64,0,62,0,0,0},
            {74,69,65,0,60,0,62,0},{65,0,69,72,74,0,0,0},
            {70,0,69,65,67,0,62,0},{64,0,0,67,69,0,0,0}
        };
        int bar=step/16,s=step%16,part=bar/8;
        auto& chord=chords[route[part%4][bar%8]];
        // A complete 64-bar cycle is 160 seconds. The second statement
        // changes the pulse and register. The transport never restarts on pause.
        if(s==0){
            for(int i=1;i<=4;++i){
                float f=hz(chord[i]);
                float side=i%2?.61f:-.61f;
                band.play(Pad,f*.998f,3.85f,.032f,side);
                band.play(Pad,f*1.002f,3.85f,.032f,-side);
            }
            band.play(Bass,hz(chord[0]),2.45f,.115f);
        }
        if(s%2==0){
            int m=call[(bar+(part==3?4:0))%8][s/2];
            if(m&&part%4!=2&&(part%4!=1||bar%2==0)){
                float accent=s==0?1.f:.67f;
                band.play(part>=4?Reed:Chime,hz(m),s==0?1.65f:1.08f,.102f*accent,.15f);
                if(s==0)band.play(Reed,hz(m-12),2.3f,.06f,-.28f);
            }
        }
        if(s%4==2||(s%4==0&&part%4==2)||(s%4==0&&pressure>.4f)){
            constexpr int keys[]={2,3,1,4,2,3,4,3};
            int n=chord[keys[(s/2+(part>=4?3:0))%8]]+12;
            band.play(Chime,hz(n),.64f,.024f+.034f*sea+.017f*pressure,(s<8?-.43f:.43f));
        }
        if(s==0||s==8||s==14||(s==5&&part%2)){
            float accent=(s==0||s==8)?1.f:.55f;
            band.play(Drum,55,.39f,(.098f*sea+.12f*pressure)*accent);
            if(s!=0)band.play(Bass,hz(chord[0]+(s==14?12:0)),.65f,.065f*sea);
        }
        if(s==4||s==12){
            band.play(Surf,0,.33f,.043f*sea+.076f*pressure,-.28f);
            band.play(Drum,145,.16f,.088f*pressure,.27f);
        }
        if(s%4==2||s%4==3)band.play(Hat,0,.095f,(s%2?.024f:.058f)*pressure,.47f);
        step=(step+1)%(16*64);
    }
    void signal(int id){
        if(cooldown[id]>0)return;
        cooldown[id]=id<=Complete?rate/16:rate/3;
        auto ring=[&](int key,float delay,float gain=.16f,float duration=.48f){
            fx.play(Chime,hz(key),duration,gain,0,delay);
        };
        switch(id){
        case Click:ring(74,0,.115f,.09f);break;
        case Accept:ring(65,0,.13f,.13f);ring(72,.054f,.12f,.19f);break;
        case Reject:ring(53,0,.16f,.18f);ring(50,.084f,.14f,.19f);break;
        case Complete:ring(74,0);ring(81,.09f,.13f);break;
        case Burst:case Impact:{
            bool deep=id==Impact;
            fx.play(Drum,deep?43.f:66.f,deep?1.9f:.58f,.37f);
            fx.play(Surf,0,deep?2.6f:.7f,.43f);
            fx.play(Hat,0,.15f,.21f);
            if(deep){
                fx.play(Surf,0,1.8f,.31f,-.47f,.17f);
                fx.play(Drum,54,1.1f,.19f,.48f,.32f);
            }
            break;
        }
        case Warning:for(int i=0;i<3;++i)ring(76,i*.32f,.19f,.26f);break;
        case Captured:ring(69,0);ring(74,.085f);ring(77,.17f,.16f,.85f);break;
        case Lost:ring(62,0);ring(57,.13f,.15f,.52f);break;
        case Deploy:case Objective:case Victory:case Defeat:{
            constexpr int fanfare[][5]={
                {62,69,74,76,77},{62,65,69,72,77},{62,60,57,53,50},{50,57,62,65,69}
            };
            auto& notes=fanfare[id==Deploy?3:id-Objective];
            bool ending=id==Victory||id==Defeat;
            duck=ending?rate*2:rate;
            float length=ending?1.65f:.8f;
            for(int i=0;i<5;++i){
                float start=i*(ending?.19f:.105f);
                ring(notes[i],start,.128f,length*.7f);
                fx.play(Reed,hz(notes[i]-12),length,.102f,i%2?.3f:-.3f,start);
            }
            break;
        }
        }
    }
    static int16_t pcm(float v){
        // A soft knee leaves headroom for coincident events.
        float excess=std::abs(v)-.65f;
        if(excess>0)v=std::copysign(.65f+.34f*excess/(.34f+excess),v);
        return int16_t(v*32767);
    }
public:
    // The offline tests use exactly the same interleaved PCM mixer as WinMM.
    void render(int16_t* out,int frames,Levels target,unsigned cues){
        // After the short fade, background windows need no synthesis. Freeze
        // the transport and discard old alerts before audio can resume.
        if(!target.effects&&effectsGain<.00001f){
            effectsGain=0;
            fx.count=0;
            cooldown.fill(0);
            duck=0;
        }
        if(!target.music&&musicGain<.00001f){
            musicGain=0;
            if(!target.effects&&!effectsGain){
                std::fill_n(out,frames*2,int16_t{0});
                return;
            }
        }
        for(int i=0;i<CueCount;++i){
            cooldown[i]=std::max(0,cooldown[i]-frames);
            if(target.effects>0&&(cues&(1u<<i)))signal(i);
        }
        float action=target.menu||target.paused?0.f:1.f;
        float volume=target.music*.01f*(target.paused?.42f:1.f);
        for(int n=0;n<frames;++n){
            sea+=(action-sea)*.00004f;
            pressure+=(action*target.intensity-pressure)*.000026f;
            if(untilNote==0){scoreStep();untilNote=rate*60/96/4;}
            --untilNote;
            Stereo music=band.sample(),effect=fx.sample();
            float a=left[il],b=right[ir];
            left[il]=music.l+.36f*b;
            right[ir]=music.r+.36f*a;
            if(++il==int(left.size()))il=0;
            if(++ir==int(right.size()))ir=0;
            musicGain+=((duck>0?.36f:1.f)*volume-musicGain)*.002f;
            effectsGain+=(target.effects*.01f-effectsGain)*.002f;
            if(duck>0)--duck;
            *out++=pcm((music.l+.28f*b)*musicGain+effect.l*effectsGain);
            *out++=pcm((music.r+.28f*a)*musicGain+effect.r*effectsGain);
        }
    }
};
}
