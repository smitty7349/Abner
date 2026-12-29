cbuffer Frame : register(b0) {
    float4 camera; // x z width height
    float4 lens; // pitch, up, time, menu
    float4 orbit; // camera right, vertical offset, active impact count
    float4 atlas; // world width, depth, terrain palette, scale
    float4 sunMap; // texel-snapped center, half extents of the light projection
    float4 pad; // deployment center, radius, mech torso yaw
    float4 impacts[8]; // center on map, radius, remaining life
    float4 paint; // player paint RGB, custom paint enabled
    float4 weather; // front type, strength, precipitation enabled, pixel scale
    float4 sunlight; // night, low sun, planet, morning
    float4 livery; // faction trim RGB, active
    float4 lightRay;
    float4 fieldOptions; // quality, team palette, service finish, lamp count
    float4 lamps[10]; // x, z, bearing, intensity
}
Texture2D<float> depths : register(t0);
SamplerComparisonState cmp : register(s0);
struct In {
    float3 p:POSITION; float3 n:NORMAL; float4 color:COLOR;
    float4 base:BASE; float4 rot:ROT; float4 info:INFO;
};
struct Out {
    float4 clip:SV_POSITION;
    float3 p:POSITION;
    float3 n:NORMAL;
    float4 color:COLOR;
    float4 aux:TEXCOORD0;
    float3 film:TEXCOORD1;
};
float2 rotate(float2 p,float2 r){return p*r.x+float2(-p.y,p.x)*r.y;}
float2 orientation(In i){
    // The command mech turns at the waist in deployment. Apply the same
    // rotation to surface normals and the shadow caster, keeping feet still.
    if(lens.w>0&&i.info.x==14){
        float a=pad.w*smoothstep(1.94,2.47,i.p.y);
        return rotate(i.rot.xy,float2(cos(a),sin(a)));
    }
    return i.rot.xy;
}
// Packed motion IDs keep articulating mesh parts independent of topology and scale.
float2 spin(In i) {
    float motion=floor(i.color.w*.1);
    float speed=motion==1?1.21:motion==2?.81:motion==4?1.76:0;
    float angle=lens.z*speed;
    return float2(cos(angle),sin(angle));
}
// Unit-specific pivots operate in model space. The same rotation applies to
// the vertex, its surface normal and the shadow pass.
float3 hinge(In i,float3 p,bool normal){
    if(i.color.w>=60&&i.color.w<70){
        float2 axle=normal?float2(0,0):float2(0,.82);
        float a=lens.z*(i.info.z>0?5.2:.75);
        p.xy=axle+rotate(p.xy-axle,float2(cos(a),sin(a)));
    }else if(i.color.w>=80&&i.info.z==3){
        float2 bow=normal?float2(0,0):float2(.72,-3.45);
        p.yz=bow+rotate(p.yz-bow,float2(cos(-2.),sin(-2.)));
    }
    return p;
}
float3 location(In i){
    float3 p=i.p;
    if(i.rot.z< -1.5){
        // Crushed roofs and a sideways lean on abandoned industrial sites.
        float collapse=i.info.w*saturate(.56+.34*p.x-.16*p.z);
        p.xz+=float2(.47,-.23)*i.info.w*max(p.y,0);
        p.y*=.81-.69*collapse;
    }else if(i.color.w>=60){
        p=hinge(i,p,false);
        if(i.color.w>=70&&i.color.w<80&&i.info.z==3){
            p.x+=sign(p.x)*.66;
            p.y-=.17;
        }
    }else if(i.color.w>=10&&i.color.w<50){
        float2 center=i.color.w>=40?float2(-.61,1.12):float2(0,0);
        p.xz=center+rotate(p.xz-center,spin(i));
        if(i.color.w>=30&&i.color.w<40)p.y+=.32*sin(lens.z*4);
    }
    if(i.info.x==14 && i.info.z>0 && p.y<2.14 && abs(p.x)<1.49){
        float angle=lens.z*7;
        float w=sign(p.x)*saturate(1.35-p.y*.64);
        p.z+=w*.45*sin(angle);
        p.y+=max(0,w*cos(angle))*.38;
    }
    if(i.color.w>=50&&i.color.w<60&&i.info.z>0&&i.rot.z>=0){
        float stride=lens.z*8;
        float foot=sign(p.x)*saturate(1.4-p.y);
        p.z+=foot*.39*sin(stride);
        p.y+=max(0,foot*cos(stride))*.24;
    }
    if(i.info.z<0){
        float dent=saturate(-i.info.z-.36)*smoothstep(-.8,1.3,p.x+.5*p.z);
        p.y*=1-.53*dent;
        p.x-=.18*dent*p.y;
    }
    p.xz=rotate(p.xz,orientation(i));
    if(i.rot.z== -1&&i.info.w<-.5&&camera.z<148){
        float wind=sin(lens.z*1.72+dot(i.base.xz,float2(.48,.31)));
        p.xz+=float2(.023,.009)*wind*p.y*p.y*(1-smoothstep(85,148,camera.z));
    }
    p.y*=.09+.91*i.info.y;
    return p*i.base.w+i.base.xyz;
}
float4 projectLight(float3 p){
    float2 ground=p.xz+lightRay.xy*p.y;
    return float4((ground-sunMap.xy)*float2(1,-1)/sunMap.zw,.8-p.y*.045,1);
}
float4 shadowVS(In i):SV_POSITION{return projectLight(location(i));}
float4 projectView(float3 p){
    float3 d=p-float3(camera.x,0,camera.y);
    d.xz=rotate(d.xz,float2(orbit.x,-orbit.y));
    return float4(2*d.x/camera.z,2*(d.y*lens.y-d.z*lens.x-orbit.z)/camera.w,.5-(d.z*lens.y+d.y*lens.x)/500,1);
}
float noise(float2 p);
Out normalVS(In i){
    Out o;
    o.p=location(i);
    o.clip=projectView(o.p);
    // Cloud cover varies more slowly than a terrain cell. Interpolate it
    // across the mesh instead of evaluating a full screen of noise.
    o.film=float3(o.clip.xy,.5);
    if(i.color.w== -1&&camera.z<164)
        o.film.z=noise(o.p.xz*.063+float2(-.043,.024)*lens.z);
    o.n=i.n;
    if(i.rot.z>=-1.5&&i.color.w>=10){
        if(i.color.w>=60)o.n=hinge(i,o.n,true);
        else if(i.color.w<50)o.n.xz=rotate(o.n.xz,spin(i));
    }
    o.n.xz=rotate(o.n.xz,orientation(i));
    o.color=i.color;
    if(i.color.w>=10)o.color.w-=10*floor(i.color.w*.1);
    if(i.rot.z==0&&i.info.w>0&&o.color.w>=0){
        // Preserve painted panels, glass and engineered light sources.
        float skin=i.info.w-4*floor(i.info.w*.25);
        if(skin>0&&o.color.w==0){
            float luma=dot(o.color.rgb,float3(.24,.64,.12));
            float3 pigment=skin==1?float3(1.95,.96,.34):skin==2?
                           float3(1.53,2.4,3.1):float3(.30,.27,.53);
            o.color.rgb=lerp(o.color.rgb,luma*pigment,.86);
        }
        if(i.info.w>=8&&o.color.w==0){
            // Warm or cool the upward-facing metal plates without
            // replacing the player's silhouette paint or illuminated seams.
            float luma=dot(o.color.rgb,float3(.24,.64,.12));
            float amount=smoothstep(.34,.87,o.n.y)*.52*livery.w;
            o.color.rgb=lerp(o.color.rgb,livery.rgb*livery.rgb*luma*2,amount);
        }
        if(fmod(i.info.w,8)>=4&&o.color.w==1)o.color.w=6;
    }
    if(i.rot.z< -1.5){
        float steel=dot(i.color.rgb,float3(.24,.64,.12));
        float3 ash=lerp(float3(.026,.035,.046),float3(.20,.21,.22),steel);
        if(o.color.w>0)ash=o.color.w==1?float3(.20,.095,.053):float3(.012,.019,.024);
        o.color=float4(ash,0);
    }else if(i.rot.z<-.5&&atlas.z>2.5){
        // Only scenery sets this rock (+1) or foliage (-1) marker.
        if(i.info.w>.5)o.color.rgb*=atlas.z<3.5?float3(1.78,.59,.29):float3(.84,.97,.78);
        if(i.info.w<-.5)o.color.rgb*=atlas.z<3.5?float3(3.1,1.02,.42):float3(.89,1.24,.88);
    }
    if(i.info.z<0){
        float soot=saturate(-i.info.z+.34*noise(o.p.xz*2)-.27);
        if(o.color.w==0)o.color.rgb*=1-.91*soot;
        if(soot>.62&&o.color.w>1)o.color=float4(.048,.031,.023,0);
    }
    o.aux=float4(i.rot.zw,i.info.xy);
    if(i.info.z==2)o.aux.w=2; // Cloaked craft that the viewer can still see.
    if(i.color.w< -1.5)o.aux.w=i.info.w;
    return o;
}
float hash(float2 p){
    float3 h=frac(float3(p.xyx)*float3(.1031,.1030,.0973));
    h+=dot(h,h.yzx+33.33);
    return frac((h.x+h.y)*h.z);
}
float noise(float2 p){
    float2 a=floor(p),b=frac(p);
    b=b*b*(3-2*b);
    return lerp(lerp(hash(a),hash(a+float2(1,0)),b.x),
                lerp(hash(a+float2(0,1)),hash(a+1),b.x),b.y);
}

// One six-vertex quad per instance. Camera-facing puffs and streaks use
// screen axes in world units. Ripples lie flat in the horizontal plane.
struct BurstOut {
    float4 clip:SV_POSITION;
    float2 uv:TEXCOORD0;
    nointerpolation float style:TEXCOORD1;
    nointerpolation float4 data:TEXCOORD2;
};
BurstOut burstVS(In i,uint id:SV_VertexID){
    BurstOut o;
    o.uv=float2(id==1||id==3||id==5?1:-1,id==0||id==1||id==3?-1:1);
    o.style=i.rot.w;
    o.data=i.info;
    float2 q=rotate(o.uv*float2(i.base.w,i.rot.z),i.rot.xy);
    if(o.style==8){
        o.clip=projectView(i.base.xyz);
        o.clip.xy+=2*(i.rot.xy+o.uv*float2(i.base.w,i.rot.z))/camera.zw;
        o.clip.z=0;
    }else if(o.style==3||o.style==5||o.style==9){
        float2 p=i.base.xz+(o.style==3?rotate(q,orbit.xy):q);
        o.clip=projectView(float3(p.x,i.base.y,p.y));
    }else{
        o.clip=projectView(i.base.xyz);
        o.clip.xy+=2*q/camera.zw;
        // Tilt smoke and glow depth toward the ground plane. Their lower
        // edges can feather over the surface without cutting into the soil.
        if(o.style==0||o.style==2)
            o.clip.z+=(q.y-i.rot.z)*min(1.4,lens.y/max(.01,lens.x))*.5/500;
    }
    return o;
}
float4 burstPS(BurstOut i):SV_TARGET {
    float2 uv=i.uv;
    float r2=dot(uv,uv);
    float a=i.data.w;
    if(i.style==9){
        clip(1-r2);
        float ash=noise(uv*9+i.data.xy);
        float bands=noise(uv*3.7-i.data.xy);
        float d=sqrt(r2)+.22*(bands-.5)+.12*(ash-.5);
        float opacity=a*(1-smoothstep(.46,.90,d))*(.55+.45*ash);
        float lip=(1-smoothstep(.015,.13,abs(d-.54)))*ash;
        float3 soot=lerp(float3(.045,.039,.045),float3(.24,.16,.103),lip);
        soot+=float3(.89,.29,.06)*lip*i.data.z*smoothstep(.52,.86,ash);
        return float4(soot*opacity,opacity);
    }
    if(i.style==8){
        float2 p=uv*float2(7,max(9,2*i.data.x+3));
        float row=p.y+.56*abs(p.x)-1.5;
        float center=clamp(round(row/4+.5*(i.data.x-1)),0,i.data.x-1);
        float edge=max(abs(p.x)-5,abs(row-4*(center-.5*(i.data.x-1)))-1.2);
        float opacity=1-smoothstep(.65,1.6,edge);
        float3 c=lerp(float3(1,.83,.35),float3(.025,.069,.103),smoothstep(-.42,.38,edge));
        return float4(c*opacity,opacity);
    }
    if(i.style==1){
        // Sparks run toward +x. The hot point leads a tapering tail.
        float w=saturate(.55+.45*uv.x);
        float streak=saturate(w-abs(uv.y))*(1-smoothstep(.55,1,uv.x));
        return float4((i.data.rgb*1.7+streak*.36)*streak*a,0);
    }
    if(i.style==2){
        float glow=saturate(1-r2);
        return float4(i.data.rgb*(a*glow*glow*glow),0);
    }
    if(i.style==3){
        float d=abs(sqrt(r2)-.85);
        float rim=1-smoothstep(.005,.043,d);
        return float4(i.data.rgb*(rim+.35*saturate(1-6.8*d))*a,0);
    }
    if(i.style==4){
        float edge=abs(uv.x)+abs(uv.y)*(.82+.29*uv.x);
        float opacity=a*(1-smoothstep(.75,1,edge));
        float3 facet=uv.y>uv.x*.29?i.data.rgb:i.data.rgb*.37;
        return float4(facet*opacity,opacity);
    }
    if(i.style==5){
        // White bow wave, diverging shoulders and a softer prop wash.
        float x=.5+.5*uv.x,y=abs(uv.y);
        float churn=noise(uv*float2(10,16)-float2(2.8*lens.z,0));
        float ridge=y-.91*sqrt(x)+.074*(churn-.5);
        float foam=1-smoothstep(.014,.11+.04*x,abs(ridge));
        float wash=(1-smoothstep(.05,.53,y))*smoothstep(.18,.52,x);
        float opacity=a*(foam*.93+wash*.74)*(.44+.66*churn)*
                      smoothstep(0,.07,x)*(1-smoothstep(.44,1,x));
        return float4(i.data.rgb*opacity,opacity*.84);
    }
    if(i.style==6){
        float wisp=noise(uv*3+float2(lens.z,0));
        float density=a*saturate(1-r2)*(.51+.63*wisp);
        return float4(i.data.rgb*density,density);
    }
    if(i.style==7){
        float x=.5+.5*uv.x;
        float stream=saturate(1-abs(uv.y)/(.50+.5*x));
        float3 c=lerp(float3(1,.86,.54),i.data.rgb,smoothstep(0,.29,x));
        return float4(c*a*stream*stream*(1-x)*(1-x)*1.55,0);
    }

    // Billowing smoke curls around the hottest parts of each puff. Advect
    // the noise with the effect's age so even a long pause freezes the flow.
    clip(.99-r2);
    float2 q=uv*2.85+float2(i.data.y,-i.data.z);
    float roll=noise(q);
    float detail=noise(2.7*q+roll+float2(0,i.data.z));
    float vapor=.68*roll+.32*detail;
    float density=.75-r2+(vapor-.5)*.52;
    float alpha=a*smoothstep(.0,.37,density);
    float light=saturate(.53+.33*uv.y-.21*uv.x+(vapor-.5)*.85);
    float3 soot=lerp(float3(.065,.055,.078),float3(.52,.485,.455),light*light);
    float heat=saturate(i.data.x+.57*(vapor-.53)+.23*(density-.56)-.13*uv.y);
    float3 c=lerp(soot,float3(.97,.18,.025),smoothstep(.06,.4,heat));
    c=lerp(c,float3(1,.68,.065),smoothstep(.37,.68,heat));
    c=lerp(c,float3(1,.97,.72),smoothstep(.65,.96,heat));
    return float4(c*alpha,alpha*(1-.14*heat));
}

float3 landSurface(float2 p,float d,float facet,float3 material,float elevation,float foliage,float tide,float fine);
float3 lowSunTint(){
    return lerp(float3(1,.53,.18),float3(1,.76,.56),sunlight.w);
}
float3 terrain(float2 p,float d,float facet,float reef,float3 material,float elevation){
    float t=lens.z;
    float detail=1-smoothstep(82,164,camera.z);
    float foliage=noise(p*.13)*.49+noise(p*.39)*.23+noise(p*1.38)*.13+noise(p*.045)*.27;
    // Blend out high frequencies across the full archipelago. Broad
    // vegetation bands and offshore shelves stay readable under the icons.
    float wide=atlas.x>1000?smoothstep(90,600,camera.z):0;
    if(wide>0){
        float region=.29+.32*noise(p*.014)+.15*noise(p*.043)+.07*noise(p*.112);
        foliage=lerp(foliage,region,wide);
    }
    float fine=.5;
    if(detail>0)fine=lerp(.5,noise(p*5.67),detail);
    float tide=sin(p.x*2.3+t+sin(p.y*1.8))*.064+sin(p.y*3.6+t*1.3)*.047;
    d+=tide+(noise(p*1.3)-.5)*.33+(fine-.5)*.12;
    [branch] if(d<-.24){
        float shoal=saturate(1+d*.115);
        float bar=smoothstep(.02,.98,reef+(foliage-.55)*.54);
        if(atlas.x>1000){
            float shelf=noise(p*.047+noise(p*.019)*3);
            shoal=max(shoal,saturate(1+d*.039)*(.5+.35*shelf));
            bar*=.72+.23*shelf;
        }
        shoal=max(shoal,bar*(.45+.35*foliage));
        float deep=saturate(.3+foliage*.72+.02*d);
        float3 col=lerp(float3(.046,.177,.325),float3(.045,.39,.51),deep);
        col=lerp(col,float3(.105,.69,.694),shoal);
        col=lerp(col,float3(.34,.83,.755),smoothstep(-2.8,-.28,d)*(.53+.42*foliage));
        // Wind ripples move across the swell. Short bright facets appear
        // only where the two moving bands align, like a sun path on water.
        float2 wind=rotate(p,float2(.974,.227));
        float waves=noise(wind*float2(.87,3.15)+float2(.11*t,.59*t));
        float small=noise(wind*float2(1.83,6.8)+float2(.28*t,-.61*t)+waves*.59);
        float shine=smoothstep(.766,.968,.57*small+.43*waves);
        col+=(small+waves-1)*.074;
        col+=float3(.83,.96,1)*shine*(.13+.55*detail)*(.51+.68*foliage);
        // The sun path follows the direction of the light across the water.
        float2 ray=normalize(lightRay.xy);
        float path=abs(dot(p-camera.xy,float2(ray.y,-ray.x)))/camera.z;
        float band=1-smoothstep(.04,.30,path+.055*(waves-.5));
        col+=lowSunTint()*sunlight.y*band*(.075+.39*shine+.075*waves);
        // Collapsing breakers follow the actual signed coast distance. Keep
        // the brightest foam close to the edge so reefs are still distinct.
        float crest=sin(d*3.9-t*1.76+.86*waves);
        float foam=smoothstep(.71,.99,crest)*smoothstep(-4.7,-.3,d);
        [branch] if(fieldOptions.x>1.5 && detail>0){
            float spray=noise(wind*float2(4.2,12.1)+float2(.3*t,1.03*t)+small);
            float glitter=smoothstep(.84,.98,spray*.62+small*.38)*band;
            col+=detail*glitter*float3(.58,.58,.49);
            foam+=detail*spray*smoothstep(-3.2,-.5,d)*smoothstep(.32,.95,crest)*.78;
        }
        float wash=smoothstep(-.91,-.24,d+.22*(small-.5));
        col+=float3(.43,.33,.23)*wash;
        col=lerp(col,float3(.87,.99,.96),saturate(.27*foam*(.45+small)+
                 .72*smoothstep(-.56,-.26,d+.13*(small-.5))));
        if(atlas.z>3.5){
            float flow=noise(p*float2(.31,1.3)+float2(.16*t,0));
            col=lerp(col,float3(.035,.47,.36),saturate(.35*deep+.52*shoal+.16*flow));
            col+=float3(.11,.18,.14)*smoothstep(.77,.99,flow)*shoal;
        }else if(atlas.z>2.5){
            col=col*float3(1.09,1.16,1.06)+float3(.01,.035,.02);
            float salt=smoothstep(-2.9,-.32,d+.74*(foliage-.4));
            col=lerp(col,float3(.83,.95,.84),salt*.67);
        }else if(atlas.z>1.5)col=col*float3(.81,.88,1.08)+float3(.03,.04,.11);
        return col;
    }else return landSurface(p,d,facet,material,elevation,foliage,tide,fine);
}
float3 landSurface(float2 p,float d,float facet,float3 material,float elevation,float foliage,float tide,float fine){
    float3 sand=lerp(float3(.72,.61,.43),float3(.94,.85,.64),foliage);
    float3 grass=lerp(float3(.20,.36,.29),float3(.70,.74,.41),smoothstep(.21,.91,foliage));
    float dry=noise(p*.051+9);
    grass=lerp(grass,float3(.68,.61,.37),smoothstep(.51,.91,dry)*.62);
    if(atlas.z>.5)grass=lerp(float3(.16,.34,.30),float3(.63,.72,.48),foliage);
    bool delta=atlas.z>3.5;
    bool desert=atlas.z>2.5&&!delta;
    bool snow=atlas.z>1.5&&atlas.z<2.5;
    if(desert){
        // Wind streaks on red earth, with a pale salt crust at the shore.
        float streaks=noise(float2(p.x*.054,p.y*.38+p.x*.15+dry*1.8));
        grass=lerp(float3(.51,.235,.16),float3(.94,.66,.38),saturate(.71*foliage+.45*streaks-.12));
        sand=lerp(float3(.77,.65,.52),float3(1,.95,.81),foliage);
    }else if(delta){
        grass=lerp(float3(.085,.315,.205),float3(.58,.78,.34),smoothstep(.18,.94,foliage));
        grass+=float3(.075,.03,.018)*dry;
        sand=lerp(float3(.56,.52,.33),float3(.92,.86,.62),foliage);
    }
    if(snow){
        sand=lerp(float3(.34,.46,.53),float3(.81,.86,.86),foliage);
        grass=lerp(float3(.33,.48,.54),float3(.81,.88,.89),smoothstep(.3,.81,foliage));
    }
    float beach=smoothstep(.68,2.71,d+2.1*(foliage-.53)+.51*(fine-.5));
    // A thin wet band is left behind as the leading edge recedes.
    sand*=lerp(float3(.73,.83,.85),1,smoothstep(.05,.77,d-.7*tide));
    sand=lerp(sand,float3(.88,1,.99),.85*(1-smoothstep(-.24,-.018,d)));
    float3 c=lerp(sand,grass,beach);
    float3 mixWeight=smoothstep(.08,.92,material+(foliage-.55)*.32);
    float3 road=lerp(float3(.47,.36,.26),float3(.88,.76,.6),foliage)+.049*(fine-.5);
    float3 ridge=snow?float3(.95,.98,1):float3(.61,.61,.53);
    float3 marsh=lerp(float3(.10,.27,.25),float3(.33,.51,.30),foliage);
    marsh+=smoothstep(.77,.88,noise(p*float2(.81,2.6)))*float3(.04,.15,.18);
    if(desert){
        float strata=sin(7.1*elevation+.18*p.x+.15*p.y+2.7*foliage);
        ridge=lerp(float3(.39,.16,.12),float3(.64,.34,.19),.48+.36*strata);
        road=lerp(float3(.69,.46,.29),float3(1,.87,.64),foliage);
        float crust=smoothstep(.36,.86,noise(p*.54)+.12*fine);
        marsh=lerp(float3(.78,.68,.58),float3(.99,.96,.91),crust);
    }else if(delta){
        ridge=lerp(float3(.36,.47,.32),float3(.83,.84,.58),foliage);
        marsh*=float3(.78,.89,1.15);
        marsh+=smoothstep(.53,.84,noise(p*float2(.72,.19)+2*dry))*float3(.01,.11,.16);
    }
    c=lerp(c,road,mixWeight.x);
    c=lerp(c,ridge+(.7*foliage-.38),mixWeight.y);
    c=lerp(c,marsh,mixWeight.z);
    if(atlas.x>1000){
        float summit=smoothstep(2.5,10,elevation);
        float3 stone=desert?float3(.57,.32,.21):snow?float3(.83,.90,.95):float3(.44,.48,.405);
        c=lerp(c,stone+(.31*foliage-.15),summit*.85);
        c*=lerp(1,.84,smoothstep(85,530,camera.z));
        c+=.009*(elevation-.8);
    }else c+=.038*(elevation-.8);
    return c+(fine-.5)*.061+(facet-.5)*.026;
}

// Projection on the deployment ground only. No interactive selection halo
// or captured objective should ever be confused with this ornamental ring.
float3 deploymentPad(float3 c,float2 p){
    float2 pt=p-pad.xy;
    float r=length(pt)/pad.z;
    if(r>1.23||r<.44)return c;
    float turn=atan2(pt.y,pt.x)/6.283185;
    float arc=abs(frac(6*turn+.027*lens.z)-.5);
    float tick=abs(frac(48*turn)-.5);
    float rail=1-smoothstep(.006,.012,abs(r-.96));
    float trace=(1-smoothstep(.016,.023,abs(r-1)))*(1-smoothstep(.38,.398,arc));
    float marks=(1-smoothstep(.028,.037,abs(r-1.09)))*(1-smoothstep(.039,.076,tick));
    float bloom=1-smoothstep(.01,.19,abs(r-1));
    c*=1-.28*bloom;
    return c+float3(.12,.83,1)*(.27*rail+.53*trace+.48*marks+.18*bloom*bloom);
}
float3 faction(float side){
    if(side<-.5)return float3(.96,.75,.32);
    if(fieldOptions.y>.5){
        if(side<.5)return float3(104,232,255)/255;
        if(side<1.5)return float3(255,165,24)/255;
        if(side<2.5)return float3(241,152,212)/255;
        if(side<3.5)return float3(0,201,133)/255;
        if(side<4.5)return float3(253,233,68)/255;
        if(side<5.5)return float3(255,102,76)/255;
        return side<6.5?float3(130,156,255)/255:float3(1,1,1);
    }
    if(side<.5)return float3(.015,.71,.94);
    if(side<1.5)return float3(.99,.245,.13);
    if(side<2.5)return float3(206,146,255)/255;
    if(side<3.5)return float3(163,231,107)/255;
    if(side<4.5)return float3(255,221,63)/255;
    if(side<5.5)return float3(255,99,184)/255;
    return side<6.5?float3(103,137,255)/255:float3(238,249,245)/255;
}
// Precipitation is drawn only over visible geometry. Rain streaks and snow
// travel at two speeds in screen space, while haze drifts across the ground.
float precipitation(float2 pixel,float speed,bool snow){
    float time=lightRay.z*speed*speed;
    float2 p=pixel*speed;
    p.x+=p.y*(snow?.14:.32);
    p.y-=time*(snow?52:472);
    if(snow)p.x+=12*sin(p.y*.013+time*1.4);
    float2 cell=snow?float2(51,54):float2(27,58);
    float2 key=floor(p/cell);
    float2 offset=(float2(hash(key),hash(key+7.3))-.5)*.6;
    float2 uv=(frac(p/cell)-.5-offset)*cell;
    float2 size=snow?float2(2.1,2.3):float2(1.1,10.4);
    return saturate(1-dot(uv/size,uv/size));
}
float3 atmosphere(float3 c,Out i){
    // Anchor the bank to the map. Its edge crosses the islands and fades
    // with height, leaving aircraft and the tops of hills easier to pick out.
    float2 front=i.p.xz*float2(.035,.063)+float2(-.078,.019)*lightRay.z+lightRay.w;
    float cloud=noise(front);
    float bank=.71*cloud+.29*noise(front*2.3+float2(3,.035*lightRay.z));
    float local=smoothstep(.19,.78,bank);
    float amount=weather.y*(i.aux.x>=0?.55:1)*lerp(.45,1,local);
    float3 mist=sunlight.z==1?float3(.94,.74,.51):sunlight.z==2?float3(.78,.92,1):float3(.77,.86,.89);
    mist=lerp(mist,lowSunTint(),.32*sunlight.y);
    mist*=lerp(1,float3(.34,.46,.66),sunlight.x);
    if(weather.x==1){
        float low=1-smoothstep(.6,5.1,i.p.y);
        return lerp(c,mist,amount*(.14+.12*local+.30*low+.085*i.film.y));
    }
    bool snow=weather.x==3;
    float3 wet=c*float3(.60,.77,.94)+float3(.032,.05,.094)*cloud;
    // Settled frost clings to open ground but leaves the sea navigable.
    float settle=(i.color.w<-.5?smoothstep(.2,3,i.color.x):0);
    float3 frost=lerp(c*float3(.87,.95,1),mist,.12+.15*cloud+.21*settle);
    c=lerp(c,snow?frost:wet,amount);
    [branch] if(weather.z>0&&camera.z<172){
        float2 pixel=i.clip.xy/weather.w;
        float falling=precipitation(pixel,1,snow)+.66*precipitation(pixel+67,1.4,snow);
        float density=weather.y*lerp(.32,1,local)*(1-smoothstep(78,172,camera.z));
        c+=lerp(mist,1,.2)*(snow?.68:.38)*falling*density;
    }
    return c;
}
float4 shield(Out i){
    float3 p=i.color.xyz;
    float2 grid=float2(atan2(p.z,p.x)*3.81972,p.y*5.5);
    float2 pitch=float2(1,1.73205);
    float2 a=frac(grid/pitch+.5)*pitch-.5*pitch;
    float2 b=frac(grid/pitch)*pitch-.5*pitch;
    float2 h=abs(dot(a,a)<dot(b,b)?a:b);
    float d=max(h.x,dot(h,float2(.5,.866025)));
    float seam=smoothstep(.46,.5,d)*(1-smoothstep(.7,.98,p.y));
    float pulse=pow(saturate(1-abs(frac(p.y*.66-lens.z*.18)-.5)*11),2);
    float rim=1-smoothstep(.025,.19,abs(p.y));
    float3 tint=i.aux.x<.5?float3(.15,.83,1):i.aux.x<1.5?float3(1,.36,.25):faction(i.aux.x);
    if(i.aux.w>1.5){
        float band=.5+.5*sin(atan2(p.z,p.x)*14+lens.z*1.7+p.y*6);
        float veil=(.045+.15*band*band+.09*pulse)*(1-smoothstep(.13,.65,p.y));
        float3 aurora=i.aux.x<.5?lerp(float3(.22,1,.57),tint,band):lerp(tint,1,.19*band);
        return float4(aurora,veil+.43*rim);
    }
    float hit=i.aux.y;
    float opacity=(.035+rim*.29+seam*.13+pulse*.085)*(.65+.35*i.aux.w);
    return float4(lerp(tint,1,.39*hit+seam*.19),saturate(opacity+hit*(.10+.47*seam)));
}
float4 mainPS(Out i):SV_TARGET {
    if(i.color.w< -1.5)return shield(i);
    float2 p=i.p.xz;
    float3 l=projectLight(i.p).xyz;
    float2 uv=float2(l.x*.5+.5,.5-l.y*.5);
    float detail=1-smoothstep(82,164,camera.z);
    float test=l.z-lerp(.005,.0017,detail);
    float lighting=fieldOptions.x<.5?1:depths.SampleCmpLevelZero(cmp,uv,test);
    [branch] if(fieldOptions.x>.5&&camera.z<44){
        // Rotated offsets spread hardware bilinear PCF over the penumbra.
        float2 offset=float2(1.16,.55)/2048;
        float2 across=float2(-offset.y,offset.x);
        float taps=depths.SampleCmpLevelZero(cmp,uv+offset,test)+depths.SampleCmpLevelZero(cmp,uv-offset,test)
                  +depths.SampleCmpLevelZero(cmp,uv+across,test)+depths.SampleCmpLevelZero(cmp,uv-across,test);
        lighting=lerp(lighting,(taps+lighting)*.2,1-smoothstep(27,44,camera.z));
    }
    float3 shade=lerp(float3(.48,.608,.758),float3(.43,.52,.75),sunlight.y);
    float3 shadow=lerp(shade,1,lighting+(1-lighting)*.30*weather.y);
    float3 c=0;
    float tag=i.color.w;
    [branch] if(tag<-.5){
        float3 face=normalize(cross(ddy(i.p),ddx(i.p)));
        if(face.y<0)face=-face;
        float slope=clamp(.38+dot(face,float3(-.31-.55*(lightRay.x-.57),.62,-.22)),.63,1.2);
        c=terrain(p,i.color.x,i.color.y,i.color.z,i.n,i.p.y)*shadow*slope;
        if(detail>0){
            float sun=smoothstep(.19,.8,i.film.z)*detail;
            c*=lerp(float3(.89,.942,.989),float3(1.097,1.047,1.012),sun+.5*(1-detail));
        }
        if(lens.w>0)c=deploymentPad(c,p);
    }else{
        float3 team=faction(i.aux.x);
        if(i.aux.x==0)team=lerp(team,paint.rgb,paint.w);
        float3 n=normalize(i.n);
        float3 sun=normalize(float3(-lightRay.x,1,-lightRay.y));
        float diffuse=saturate(dot(n,sun));
        float3 base=pow(max(i.color.rgb,.00001),.455);
        if(tag==1||tag==6){
            base=team;
            if(fieldOptions.z>0&&i.aux.x==0){
                float gloss=saturate(.5+.5*dot(n,float3(-.4,.3,.9)));
                float3 rim=fieldOptions.z>3.5?float3(.24,1,.91):lerp(team,1,.58);
                base=lerp(team,rim,.79*pow(gloss,4));
            }
        }
        // Sub, Kraken and Ghost share the same partially submerged finish.
        if(i.aux.z==6||i.aux.z==46||i.aux.z==47)base=lerp(base,float3(.04,.36,.46),.34);
        c=base*(float3(.46,.529,.637)+n.y*.119+diffuse*float3(.695,.60,.457))*shadow;
        if(i.aux.x>=0){
            float3 eye=float3(-orbit.y*lens.y,lens.x,orbit.x*lens.y);
            float fresnel=pow(saturate(1-abs(dot(n,eye))),3);
            float glint=pow(saturate(dot(n,normalize(sun+eye))),25);
            c+=float3(.31,.6,.8)*fresnel*(.17+.12*detail);
            c+=lerp(float3(1,.88,.69),lowSunTint(),sunlight.y)*glint*(.27+.15*sunlight.y)*lighting;
        }
        if(tag==2)c=float3(.84,.95,1)+.07*sin(lens.z*3);
        if(tag==4)c=float3(.37,.95,1)*(.95+.12*sin(lens.z*3+i.p.y))+.13*diffuse;
        if(tag==5)c=float3(1,.62,.12)*(.87+.13*sin(lens.z*4));
        if(tag==6)c+=.12+.13*team;
        if(tag==1&&i.aux.z==22)c*=.62+.18*sin(lens.z*1.4);
        if(tag==3)c=float3(1,.71,.19)*(.68+.45*diffuse);
        if(i.aux.w==2&&i.aux.x>=0){
            float scan=.5+.5*cos(i.p.y*24-lens.z*3.7);
            c=c*.32+team*(.1+.35*scan)+float3(.02,.06,.12);
        }
        if(i.aux.w<1)c=lerp(c,team,.46)+.15*step(.8,frac(i.p.y*3-lens.z));
        if(i.aux.y>0)c=lerp(c,float3(1,.85,.65),i.aux.y*.67);
    }
    if(tag<=0&&lens.w==0){
        // Preserve team paint, glass, ore lights and beacons at night.
        // A lower contrast shift on mobile units keeps dark hulls legible.
        float terrainWeight=i.aux.x<0?1:.58;
        float3 horizon=lerp(float3(1.19,.82,.66),float3(1.05,.94,1.06),sunlight.w);
        float3 ambient=lerp(1,horizon,sunlight.y);
        ambient=lerp(ambient,float3(.38,.51,.79),sunlight.x);
        if(sunlight.z==1)ambient*=float3(1.1,.963,.84);
        if(sunlight.z==2)ambient*=float3(.88,1,1.11);
        c=c*lerp(1,ambient,terrainWeight)+float3(.013,.024,.059)*sunlight.x;
        c+=lowSunTint()*sunlight.y*lighting*(.078+.047*i.film.y);
    }
    [loop] for(int j=0;j<int(fieldOptions.w);++j){
        float4 lamp=lamps[j];
        float2 d=p-lamp.xy;
        float r2=dot(d,d);
        if(lamp.w<0){
            float intensity=saturate(1-r2/36);
            c+=float3(1,.49,.14)*(-lamp.w*sunlight.x*intensity*intensity*.78);
        }else if(r2<324){
            float axial=dot(d,float2(cos(lamp.z),sin(lamp.z)));
            float lateral=sqrt(max(0,r2-axial*axial));
            float cone=smoothstep(1,4,axial)*(1-smoothstep(10,18,axial));
            cone*=1-smoothstep(.06,.22,lateral/max(axial,1));
            float pool=saturate(1-r2/57);
            c+=(float3(.43,.59,.64)*cone+float3(.56,.37,.18)*pool*pool)*lamp.w*sunlight.x*.65;
        }
    }
    // Let the wave follow the actual slopes and light nearby silhouettes.
    [loop] for(int k=0;k<int(orbit.w);++k){
        float4 impact=impacts[k];
        float age=1-impact.w;
        float radius=length(p-impact.xy)/impact.z;
        float falloff=saturate(1-radius*.84);
        c+=float3(1,.43,.105)*falloff*falloff*(1-smoothstep(.01,.42,age))*.76;
        if(tag<-.5){
            float d=radius-(1.14-1.08*pow(saturate(1-age*2.72),2));
            float rim=1-smoothstep(.003,.019,abs(d));
            float ring=saturate(1-abs(d+.036)*10);
            c+=float3(1,.78,.46)*(rim*.84+ring*.38)*(1-smoothstep(.12,.35,age));
            c*=1-.42*smoothstep(.04,.31,age)*saturate(1.1-radius*1.6)*smoothstep(0,.37,impact.w);
        }
    }
    float rim=min(min(p.x,p.y),min(atlas.x-p.x,atlas.y-p.y));
    float haze=smoothstep(.16,1,i.film.y)*detail*saturate(lens.y*1.4);
    float3 air=lerp(float3(.52,.74,.85),lowSunTint(),sunlight.y);
    c=lerp(c,air,haze*(.097+.23*lens.w+.14*sunlight.y));
    [branch] if(weather.x>0)c=atmosphere(c,i);
    if(lens.w==0){
        float2 grid=step(.985,frac(p/6));
        c=lerp(c,float3(.044,.10,.15)+(grid.x+grid.y)*.037+(c*.052),1-smoothstep(-.15,.12,rim));
        c+=.15*(1-smoothstep(.02,.13,abs(rim)));
    }else{
        c*=1-.2*smoothstep(.25,1.85,dot(i.film.xy,i.film.xy));
    }
    return float4(c,1);
}
