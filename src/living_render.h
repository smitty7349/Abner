// Baked once with the other procedural meshes. One deck section per grid cell.
static void fieldMeshes(vector<Vertex>& data,std::array<Piece,Renderer::meshSlots>& pieces){
    using namespace flagship_mesh;
    Mesh m;
    auto bake=[&](int slot){
        pieces[slot]={UINT(data.size()),UINT(m.vertices.size())};
        data.insert(data.end(),m.vertices.begin(),m.vertices.end());
        m.vertices.clear();
    };
    for(bool temporary:{false,true}){
        m.plate(track,{0,.15f,0},3.2f,1.02f,.26f,.04f,1);
        m.plate(temporary?alloy:steel,{0,.4f,0},3.1f,.98f,.11f,.03f,1);
        for(float s:{-1.f,1.f}){
            m.plate(ink,{s*.72f,.51f,0},.47f,.99f,.025f,.02f,1);
            m.plate(temporary?amber:light,{s*1.37f,.52f,0},.08f,.57f,.04f);
            if(temporary)m.plate({.51f,.19f,.052f},{s*1.59f,-.04f,0},.45f,.96f,.48f);
            else{
                m.plate(alloy,{s*1.54f,0,0},.14f,.15f,.93f);
                m.plate(hull,{s*1.54f,.88f,0},.13f,1.02f,.13f,.02f,1);
            }
        }
        bake(temporary?Renderer::FloatSpan:Renderer::SteelSpan);
    }
    // An uneven rim of ejecta catches directional light above the impact decal.
    for(int n=0;n<22;++n){
        auto point=[](int i,int row){
            V d=unit(i*pi/11);
            float j=sinf((i%22)*34.6f);
            float r=(row==0?.41f:row==1?.7f:1.f)+.072f*j;
            return Mesh::Point{d.x*r,row==1?.093f+.051f*j:-.028f,d.z*r};
        };
        for(int row=0;row<2;++row){
            auto a=point(n,row),b=point(n+1,row),c=point(n+1,row+1),d=point(n,row+1);
            flagship_mesh::Paint tint=row?flagship_mesh::Paint{.094f,.058f,.036f}:flagship_mesh::Paint{.029f,.019f,.014f};
            m.face(tint,a,b,c);m.face(tint,a,c,d);
        }
    }
    bake(Renderer::Crater);
}

static void fieldLighting(FrameParams& frame,const Game& g,const View& v,int viewer,bool reduced,float partial){
    int count=0;
    auto lamp=[&](V p,float angle,float strength){
        V pixel=v.screen(p);
        float margin=18*v.scale();
        if(pixel.x< -margin||pixel.z< -margin||pixel.x>v.w+margin||pixel.z>v.h+margin||count>=10)return;
        auto& out=frame.lamps[count++];
        out[0]=p.x;out[1]=p.z;out[2]=angle;out[3]=strength;
    };
    // Directional lamps illuminate terrain and nearby hulls. A negative
    // strength denotes a short radial weapon flash.
    for(auto& e:g.all)if(e.up()&&!e.reboot&&e.disabledUntil<=g.ticks&&
       (viewer<0||e.side==viewer||g.seen(e,viewer)==2)&&
       (e.k==HQ||e.k==Radar||e.k==Turret||e.k==Depot)){
        lamp(e.p,e.id*2.37f+(reduced?0:(g.time+partial)*.76f),e.k==HQ?1.f:.73f);
        if(count==6)break;
    }
    if(!reduced)for(auto& f:g.fx)if(!f.burst){
        lamp(f.a,0,-(1-f.age(partial)));
        lamp(f.b,0,-f.age(partial));
        if(count==10)break;
    }
    frame.fieldOptions[3]=float(count);
}

template<class Add>
static void fieldEffects(Add add,vector<Instance>& particles,const Game& g,const View& v,int viewer,bool reduced,float partial){
    for(auto& span:g.field.spans){
        V step=norm(span.b-span.a);
        int length=int(dist(span.a,span.b));
        float yaw=step.x?pi*.5f:0;
        for(int i=0;i<=length;++i){
            V p=span.a+step*float(i);
            if(span.hp)add(instance(span.until?Renderer::FloatSpan:Renderer::SteelSpan,p,0,1,yaw));
            else if(i<2||i>length-2)add(derelict(Rock,p,-.14f,.77f,i*.7f,.6f));
        }
    }
    auto known=[&](int i){
        if(viewer<=0)return viewer<0||g.cover[i].cleared;
        for(auto& e:g.all)if(e.side==viewer&&e.up()&&sq(e.p-g.nav.pos(i))<225)return true;
        return false;
    };
    for(auto& s:g.field.scars){
        bool nuke=s.radius==nukeRadius;
        if(!nuke&&!known(g.nav.cell(s.p)))continue;
        float y=g.nav.height(s.p);
        if(!add(instance(Renderer::Crater,s.p,y,s.radius,s.p.x)))continue;
        bursts::Burst ash{particles,s.p,y+.061f,s.radius,0,0};
        ash.add(bursts::Scorch,{},0,1.43f,1.43f,{s.p.x,s.p.z,nuke?.45f:.04f},.97f);
    }
    V wind=g.field.drift(g);
    for(auto& fire:g.field.flames){
        if(!known(fire.cell))continue;
        V p=g.nav.pos(fire.cell);
        V pixel=v.screen(p);
        float margin=18*v.scale();
        if(pixel.x< -margin||pixel.z< -margin||pixel.x>v.w+margin||pixel.z>v.h+margin)continue;
        float life=clamp(((fire.until-g.ticks)*dt-partial)*.5f,0.f,1.f);
        float time=reduced?0:g.time+partial;
        bursts::Burst b{particles,p,g.nav.height(p),1,time,float(fire.cell%93)};
        b.add(bursts::Glow,{},.41f,1.68f,1.34f,bursts::gold,.82f*life);
        for(int j=0;j<4;++j){
            float t=fmodf(time*.72f+b.seed*.3f+j*.25f,1.f);
            b.puff(wind*(t*t*2.2f),.4f+t*3.5f,.48f+.57f*t,1.2f-2*t,.83f*(1-t)*life,j,1.42f);
        }
        b.add(bursts::Glow,wind*.13f,.72f,.54f,1.15f,bursts::hot,.93f*life);
    }
}
