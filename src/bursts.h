#pragma once
#include "app.h"

namespace riven::bursts {
// One batch for the entire view. Each particle is reconstructed from its
// parent's age, so it needs no simulation state and never consumes game RNG.
enum Style {Plume,Spark,Glow,Ring,Chip,Wake,Dust,JetStream,Insignia,Scorch}; // burstPS in world.hlsl
struct Tint {float r,g,b;};
constexpr Tint gold{1,.52f,.12f},ice{.54f,.90f,1},hot{1,.84f,.46f};

// One fixed-size chevron stack beside the HP bar, even with motion disabled.
inline void insignia(vector<Instance>& batch,const View& v,const Entity& e,float y,int level){
    float k=v.scale(),size=e.type().size;
    float x=clamp(size*k*.8f,11.f,39.f)+9;
    float above=max(12.f,(size+1.25f)*v.up*k+5);
    float halfHeight=max(9.f,2.f*level+3);
    batch.push_back({e.p.x,y,e.p.z,7/k,x/k,above/k,halfHeight/k,float(Insignia),float(level),0,0,1});
}

inline float ramp(float t,float from,float to){
    float x=clamp((t-from)/(to-from),0.f,1.f);
    return x*x*(3-2*x);
}
struct Burst {
    vector<Instance>& batch;
    V origin;
    float floorY,radius,t,seed;

    // Work in local coordinates measured in fireball radii. Use the ordinary
    // instance stream for center, two sizes, orientation and four style values.
    void add(Style style,V offset,float y,float width,float height,Tint c,float a,V axis={1,0}){
        if(a<.004f||width<=0||height<=0)return;
        V p=origin+offset*radius;
        batch.push_back({p.x,floorY+y*radius,p.z,width*radius,axis.x,axis.z,height*radius,
                         float(style),c.r,c.g,c.b,a});
    }
    void puff(V p,float y,float size,float heat,float alpha,int id,float aspect=1){
        add(Plume,p,y,size,size*aspect,{heat,seed+id*7.1f,t*3.3f},alpha);
    }
    // A small welding head follows the rising frame. Reconstruct a fan
    // of falling sparks from match time, including after a loaded save.
    void weld(float progress){
        float phase=t*2.35f+seed;
        V rim=unit(phase)*.74f;
        float level=.24f+.84f*progress;
        add(Glow,rim,level,.51f,.33f,ice,.76f+.14f*cosf(t*14));
        add(Glow,rim,level,.22f,.11f,hot,.96f);
        for(int i=0;i<5;++i){
            float age=fmodf(t*2.9f+seed+i*.2f,1.f);
            V offset=rim+unit(phase+i*1.9f)*(.37f*age);
            float height=level+age*(.39f+.13f*cosf(i*2.1f)-age*.88f);
            add(Spark,offset,height,.074f,.017f,gold,.89f*(1-age),norm({cosf(phase+i),.4f-1.76f*age}));
        }
    }
    void wave(float age,float reach,float height,Tint c,float alpha){
        if(age<=0||age>=1)return;
        float r=reach*(.08f+age*(2-age));
        add(Ring,{},height,r,r,c,alpha*(1-ramp(age,.14f,1)));
    }
    void fireball(float y,bool large){
        float age=large?t*2.4f:t;
        float spread=1-(1-age)*(1-age);
        float flash=1-ramp(age,.01f,.30f);
        float heat=1-ramp(age,.12f,.58f);
        float fade=1-ramp(age,.34f,1);
        add(Glow,{},y+.25f,2.7f,2.7f,gold,(large?.67f:.36f)*flash);
        if(!large){
            for(int i=0;i<7;++i){
                float phase=seed+2.4f*i;
                float rise=.97f+.57f*sinf(phase*5);
                V p=unit(phase)*(.65f*spread)+V{.65f,-.17f}*(age*age);
                puff(p,y+.27f+rise*age,.28f+.48f*spread,.66f*heat-.12f,.78f*fade,i);
            }
        }
        for(int i=0;i<6;++i){
            float phase=seed+2.4f*i;
            float size=(.46f+.23f*sinf(phase*3.2f))*(.65f+ramp(age,0,.15f));
            puff(unit(phase)*(.63f*spread),y+.27f+(.82f+.52f*cosf(phase))*age,
                 size,.92f*heat-.07f,.91f*(1-ramp(age,.27f,.71f)),10+i);
        }
        float core=.47f+.46f*ramp(age,0,.17f);
        puff({},y+.31f+.54f*age,core,1.15f*heat,1-ramp(age,.25f,.61f),19);
        add(Glow,{},y+.28f,1.77f,1.77f,gold,(large?.50f:.25f)*heat);
        add(Glow,{},y+.27f,1.27f,1.27f,hot,(large?1.f:.58f)*flash);
        add(Glow,{},y+.26f,2.15f,.17f,hot,.55f*flash);
    }
    void column(){
        // The low, outward-moving skirt separates from the rising cap.
        float lift=1-powf(1-t,5.f);
        float top=.44f+2.69f*lift+.48f*t;
        float spread=.12f+1.12f*lift;
        float heat=1-ramp(t,.13f,.63f);
        float density=ramp(t,.025f,.14f)*(1-ramp(t,.46f,1));
        V wind=V{.58f,-.22f}*(t*t);
        for(int i=0;i<21;++i){
            float phase=seed+2.4f*i;
            V p=unit(phase)*((.82f+.97f*lift)*(.95f+.12f*sinf(phase*3)));
            puff(p,.17f+.4f*t,.36f+.26f*lift,.48f*heat-.17f,.55f*density,20+i,.65f);
        }
        for(int i=0;i<11;++i){
            float u=i*.09f;
            V curl=unit(i*2.4f+seed+t*5)*(.26f*(1-u));
            puff(curl+wind*u,u*top,.43f+.57f*fabsf(u-.54f),.73f*heat-.08f,
                 .86f*density,45+i,1.25f);
        }
        add(Glow,wind,top-.47f,1.95f,1.1f,gold,.68f*density*heat);
        // A rolling rim with staggered lobes, then a second, hotter layer.
        for(int i=0;i<26;++i){
            float phase=i*2.4f+seed;
            float roll=phase*4.5f+5*t;
            float size=.38f+.27f*lift+.16f*sinf(phase*2);
            float ring=i<16?spread:.56f*spread;
            V p=wind+unit(phase)*ring*(1+.12f*cosf(roll));
            float y=top+(i<16?-.17f:.22f)+.21f*sinf(roll);
            puff(p,y,size,(i<16?.67f:.85f)*heat-.12f+.08f*cosf(roll),
                 .92f*density,60+i,.93f);
        }
        puff(wind,top+.31f,.87f,.92f*heat-.18f,.94f*density,99,.82f);
        add(Glow,wind,top+.11f,1.75f,1.55f,gold,.32f*density*heat);
    }
    void debris(const View& v,float y,bool sea,bool large){
        // Take the projected tangent of each arc for the trailing sparks.
        float pixel=1/(radius*v.scale());
        int count=large?46:sea?25:17;
        for(int i=0;i<count;++i){
            float a=seed+i*2.4f;
            float age=t/((large?.36f:.68f)*(1+.33f*sinf(4.2f*a)));
            if(age>=1)continue;
            float peak=.38f+1.14f*(.5f+.5f*sinf(7.2f*a));
            V range=unit(a)*(1.94f+.82f*cosf(1.7f*a));
            V p=range*age;
            float h=(y+.22f)*(1-age*age)+4*peak*age*(1-age);
            float dy=4*peak*(1-2*age)-2*(y+.22f)*age;
            V axis=norm({dot(v.right,range),dy*v.up-dot(perp(v.right),range)*v.pitch});
            float fade=1-ramp(age,.56f,1);
            float width=max(pixel*1.28f,large?.012f:.031f);
            bool spray=sea&&i%2==0;
            add(Spark,p,h,.25f-.19f*age,width,spray?ice:gold,fade,axis);
            if(i%4==1&&!large){
                add(Chip,p,h,.097f,.055f,{.34f,.24f,.18f},fade,unit(a+age*17));
            }else{
                add(Glow,p,h,width*3,width*3,spray?ice:hot,.65f*fade);
            }
        }
    }
};

// No trail history. Every emitter belongs to one currently visible unit, so
// crossing the fog boundary cannot disclose a contact or its last heading.
inline void exhaust(vector<Instance>& batch,const View& v,Kind k,V p,float y,float face,float scale,float time){
    V wing=unit(face),back=perp(wing);
    Burst b{batch,p,y,scale,time,0};
    auto engine=[&](float x,float z,float h,float size,float drop=0.f){
        V axis{dot(back,v.right),-dot(back,perp(v.right))*v.pitch-drop*v.up};
        float reach=len(axis);
        float span=size*(.84f+.08f*sinf(13*time+x));
        for(float s:{-1.f,1.f}){
            V nozzle=wing*(s*x)+back*z;
            b.add(Glow,nozzle,h,.49f*size,.49f*size,ice,.58f);
            b.add(JetStream,nozzle+back*span,h-drop*span,span*reach,.205f*size,ice,.94f,norm(axis));
        }
    };
    switch(k){
        case Jet:engine(.25f,1.53f,.39f,1);break;
        case Bomber:engine(1.06f,.90f,.7f,1.25f);break;
        case Tempest:engine(2.13f,1.96f,.52f,2.4f);engine(4.31f,3.46f,.52f,2.4f);break;
        case Gunship:engine(1.71f,-.36f,.29f,.96f,1.26f);break;
        case Ferry:engine(1.68f,-1.21f,.42f,.8f,1.14f);engine(2.83f,-1.21f,.42f,.8f,1.14f);break;
        case Phantom:engine(.42f,1.67f,.37f,.87f);break;
        case Valkyrie:engine(2.16f,-1.03f,-.18f,.8f,1.52f);engine(2.16f,1.31f,-.18f,.8f,1.52f);break;
        case Swarm:engine(3.24f,2.94f,.46f,1.46f);break;
        default:break;
    }
}
inline void motion(vector<Instance>& batch,const Landscape& land,const View& v,const Entity& e,float y,float time){
    if(e.plane()){
        exhaust(batch,v,e.k,e.p,y,e.face,1,time);
        return;
    }
    V wing=unit(e.face),back=perp(wing);
    float size=e.type().size;
    Burst b{batch,e.p,y,1,time,0};
    if(land.coast(e.p)<0){
        float reach=3.2f*size;
        b.add(Wake,back*(reach*.56f),.071f-y,reach,1.91f*size,ice,submarine(e.k)?.34f:.78f,back);
    }else{
        // Two faint puffs recede from the tracks. Stagger their births and
        // taper both ends of the cycle so new puffs never pop into view.
        float s=min(2.1f,size);
        Tint soil=land.biome()==2?Tint{.78f,.88f,.95f}:Tint{.78f,.65f,.44f};
        for(float side:{-1.f,1.f}){
            float t=fmodf(time*1.38f+e.id*.273f+side*.25f+1,1.f);
            V offset=back*(s*(.72f+t*1.66f))+wing*(side*s*.59f);
            float width=s*(.52f+t*.47f);
            b.add(Dust,offset,.17f+t*.47f,width,width*.69f,soil,.36f*sinf(t*pi));
        }
    }
}

inline void specialist(vector<Instance>& batch,const Game& g,const Entity& e,float y,float partial){
    float time=g.time+partial,remaining=(e.abilityUntil-g.ticks)*dt-partial;
    Burst b{batch,e.p,y,1,time,float(e.id%17)};
    if(e.guardUntil>g.ticks){
        float r=1.7f*e.type().size;
        b.add(Ring,{},.16f,r,r,gold,.34f+.1f*sinf(5*time));
    }
    if(e.disabledUntil>g.ticks){
        float phase=time*5+e.id;
        for(int i=0;i<3;++i){
            V p=unit(phase+i*2*pi/3)*e.type().size;
            b.add(Spark,p,1.62f+.26f*sinf(phase),.62f,.1f,gold,.98f,unit(phase+i));
        }
    }
    if(e.k==Vanguard&&remaining>0){
        V x=unit(e.face),z=perp(x);
        for(float side:{-1.f,1.f}){
            if(remaining>3.6f)
                b.add(Glow,x*(side*.71f)+z*.87f,0,.76f,2.f,ice,.88f);
            b.add(Glow,x*(side*1.39f)-z*.11f,3.11f,.83f,.52f,ice,.49f);
        }
    }else if(e.k==Mole&&remaining>0){
        for(int i=0;i<4;++i){
            float phase=fmodf(time*1.9f+.25f*i,1.f);
            b.add(Dust,unit(e.face+i*pi*.5f)*(1+phase),1+.44f*phase,.72f,.64f,
                  {.78f,.63f,.49f},.5f*sinf(phase*pi));
        }
    }else if(e.k==Valkyrie&&e.repairFlash>0){
        b.add(Glow,{},1.6f,1.45f,1.24f,ice,.55f);
    }else if(e.k==Eclipse){
        b.add(Glow,{},1.75f,1.9f,1.9f,ice,remaining>0?.92f:.28f);
    }else if(e.k==GhostSub||e.k==Sweeper){
        float phase=fmodf(time*.38f+e.id*.11f,1.f);
        float r=1.8f+4.6f*phase;
        b.add(Ring,{},.12f,r,r,ice,.36f*(1-phase));
    }
}

inline void emit(vector<Instance>& batch,const Landscape& land,const View& v,const Effect& f,float partial,bool reduced){
    bool large=f.nuclear;
    float r=large?f.y2*.32f:min(4.75f,.67f+.85f*f.y2);
    float floorY=land.height(f.a);
    V screen=v.screen(f.a,floorY+f.y1);
    float margin=r*v.scale()*(large?5.f:3.4f);
    if(screen.x< -margin||screen.x>v.w+margin||screen.z< -margin||screen.z>v.h+margin)return;
    float t=f.age(partial);
    float y=f.y1/r;
    bool air=f.y1>2,sea=!air&&land.coast(f.a)<0;
    Burst b{batch,f.a,floorY,r,t,fmodf(f.a.x*3.08f+f.a.z*1.3f,2*pi)};
    if(reduced){
        // Retain the location cue without flashes, flying debris or shock waves.
        float size=large?3.55f:1.41f;
        b.add(Ring,{},y+.16f,size,size,sea?ice:hot,.64f*(1-t));
        b.add(Glow,{},y+.21f,size,size,sea?ice:hot,.35f*(1-t));
        return;
    }
    if(large){
        // The primary wave is shaded directly on the terrain in local views.
        if(v.overview())b.wave(t*2.7f,4.1f,.1f,hot,1);
        b.wave((t-.041f)*2.83f,3.36f,.31f,sea?ice:hot,.64f);
        b.column();
    }else{
        b.wave(t*1.48f,2.8f,y+.16f,sea?ice:hot,air?.39f:.68f);
        if(sea)b.wave((t-.10f)*1.25f,2.46f,.13f,ice,.51f);
    }
    if(!large&&r*v.scale()<8){
        b.puff({},y+.4f+t,1.44f,1-ramp(t,.12f,.66f),1-ramp(t,.37f,1),0);
        b.add(Glow,{},y+.2f,2,2,hot,1-ramp(t,0,.46f));
        return;
    }
    if(!large||t<.32f)b.fireball(y,large);
    b.debris(v,y,sea,large);
}
}
