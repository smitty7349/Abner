cbuffer Frame : register(b0) {
    float4 camera; // x z width height
    float4 lens; // pitch, up, time, menu
    float4 orbit; // camera right, vertical offset, unused
    float4 atlas; // world width, depth, map number, scale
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
    float4 aux:TEXCOORD;
};
float2 rotate(float2 p,float2 r){return p*r.x+float2(-p.y,p.x)*r.y;}
// Packed motion IDs keep articulating mesh parts independent of topology and scale.
float2 spin(In i) {
    float motion=floor(i.color.w*.1);
    float speed=motion==1?1.21:motion==2?.81:motion==4?1.76:0;
    float angle=lens.z*speed;
    return float2(cos(angle),sin(angle));
}
float3 location(In i){
    float3 p=i.p;
    if(i.rot.z< -1.5){
        // Crushed roofs and a sideways lean on abandoned industrial sites.
        float collapse=i.info.w*saturate(.56+.34*p.x-.16*p.z);
        p.xz+=float2(.47,-.23)*i.info.w*max(p.y,0);
        p.y*=.81-.69*collapse;
    }else if(i.color.w>=10){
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
    p.xz=rotate(p.xz,i.rot.xy);
    p.y*=.09+.91*i.info.y;
    return p*i.base.w+i.base.xyz;
}
float4 projectLight(float3 p){
    float2 ground=p.xz+float2(.57,.39)*p.y;
    float2 center=.5*atlas.xy;
    return float4((ground-center)*float2(1,-1)/(center+float2(10,12)),.8-p.y*.045,1);
}
float4 shadowVS(In i):SV_POSITION{return projectLight(location(i));}
Out normalVS(In i){
    Out o;
    o.p=location(i);
    float3 d=o.p-float3(camera.x,0,camera.y);
    d.xz=rotate(d.xz,float2(orbit.x,-orbit.y));
    o.clip=float4(2*d.x/camera.z,2*(d.y*lens.y-d.z*lens.x-orbit.z)/camera.w,.5-(d.z*lens.y+d.y*lens.x)/500,1);
    o.n=i.n;
    if(i.color.w>=10&&i.rot.z>=-1.5)o.n.xz=rotate(o.n.xz,spin(i));
    o.n.xz=rotate(o.n.xz,i.rot.xy);
    o.color=i.color;
    if(i.color.w>=10)o.color.w-=10*floor(i.color.w*.1);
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
    o.aux=float4(i.rot.zw,i.info.xy);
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
float3 terrain(float2 p,float d,float facet,float reef,float3 material,float elevation){
    float t=lens.z;
    float foliage=noise(p*.13)*.49+noise(p*.39)*.23+noise(p*1.38)*.13+noise(p*.045)*.27;
    float fine=hash(floor(p*6));
    float tide=sin(p.x*3.2+t+sin(p.y*1.8))*.06+sin(p.y*5+t*1.3)*.04;
    d+=tide+(noise(p*1.3)-.5)*.33;
    if(d<-.24){
        float shoal=saturate(1+d*.13);
        float bar=smoothstep(.02,.98,reef+(foliage-.55)*.54);
        shoal=max(shoal,bar*(.45+.35*foliage));
        float deep=saturate(.3+foliage*.72+.02*d);
        float3 col=lerp(float3(.055,.20,.33),float3(.06,.39,.51),deep);
        col=lerp(col,float3(.17,.7,.71),shoal);
        float small=noise(p*float2(1.9,6.5)+float2(.24*t,-.65*t));
        float waves=noise(p*float2(.83,3.8)+float2(.11*t,.6*t));
        float surf=sin(d*4.7+t*1.58+small*2);
        col+=(small+waves-1)*.069+smoothstep(.81,.99,(waves+small)*.5)*.44;
        col+=smoothstep(.67,1,surf)*.16*shoal;
        col+=smoothstep(-.83,-.23,d)*float3(.46,.26,.22);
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
    }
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
    float3 c=lerp(sand,grass,smoothstep(.68,2.71,d+2.1*(foliage-.53)));
    float3 mixWeight=smoothstep(.08,.92,material+(foliage-.55)*.32);
    float3 road=lerp(float3(.47,.36,.26),float3(.88,.76,.6),foliage)+.055*(fine-.5);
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
    c+=.038*(elevation-.8);
    return c+(fine-.5)*.036+(facet-.5)*.026;
}
float3 faction(float side){
    if(side<-.5)return float3(.96,.75,.32);
    if(side<.5)return float3(.015,.71,.94);
    if(side<1.5)return float3(.99,.245,.13);
    return side<2.5?float3(206,146,255)/255:float3(163,231,107)/255;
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
    float hit=i.aux.y;
    float opacity=(.035+rim*.29+seam*.13+pulse*.085)*(.65+.35*i.aux.w);
    return float4(lerp(tint,1,.39*hit+seam*.19),saturate(opacity+hit*(.10+.47*seam)));
}
float4 mainPS(Out i):SV_TARGET {
    if(i.color.w< -1.5)return shield(i);
    float2 p=i.p.xz;
    float3 l=projectLight(i.p).xyz;
    float2 uv=float2(l.x*.5+.5,.5-l.y*.5);
    float lighting=depths.SampleCmpLevelZero(cmp,uv,l.z-.005);
    float3 shadow=lerp(float3(.49,.59,.70),1,lighting);
    float3 c=0;
    float tag=i.color.w;
    if(tag<-.5){
        float3 face=normalize(cross(ddy(i.p),ddx(i.p)));
        if(face.y<0)face=-face;
        float slope=clamp(.38+dot(face,float3(-.31,.62,-.22)),.63,1.2);
        c=terrain(p,i.color.x,i.color.y,i.color.z,i.n,i.p.y)*shadow*slope;
    }else{
        float3 team=faction(i.aux.x);
        float3 n=normalize(i.n);
        float diffuse=saturate(dot(n,normalize(float3(-.57,1,-.39))));
        float3 base=pow(max(i.color.rgb,.00001),.455);
        if(tag==1)base=team;
        if(i.aux.z==6)base=lerp(base,float3(.04,.36,.46),.34);
        c=base*(float3(.49,.54,.65)+n.y*.128+diffuse*float3(.61,.56,.43))*shadow;
        c+=pow(saturate(dot(n,normalize(float3(-.3,1,.2)))),30)*.07*lighting;
        if(tag==2)c=float3(.84,.95,1)+.07*sin(lens.z*3);
        if(tag==4)c=float3(.37,.95,1)*(.95+.12*sin(lens.z*3+i.p.y))+.13*diffuse;
        if(tag==5)c=float3(1,.62,.12)*(.87+.13*sin(lens.z*4));
        if(tag==1&&i.aux.z==22)c*=.62+.18*sin(lens.z*1.4);
        if(tag==3)c=float3(1,.71,.19)*(.68+.45*diffuse);
        if(i.aux.w<1)c=lerp(c,team,.46)+.15*step(.8,frac(i.p.y*3-lens.z));
        if(i.aux.y>0)c=lerp(c,float3(1,.85,.65),i.aux.y*.67);
    }
    float rim=min(min(p.x,p.y),min(atlas.x-p.x,atlas.y-p.y));
    if(lens.w==0){
        float2 grid=step(.985,frac(p/6));
        c=lerp(c,float3(.044,.10,.15)+(grid.x+grid.y)*.037+(c*.052),1-smoothstep(-.15,.12,rim));
        c+=.15*(1-smoothstep(.02,.13,abs(rim)));
    }
    return float4(c,1);
}
