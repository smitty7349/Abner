#include "app.h"
#include "bursts.h"
#include "reinforcement_mesh.h"
#include "experimental_mesh.h"
#include <d3dcompiler.h>
#include <dxgi1_6.h>
#include <fstream>

namespace riven {
// Matches the Frame constant buffer in world.hlsl. At most one live
// tactical detonation per side, including eight-side Frontier games.
struct FrameParams {
    float camera[4],lens[4],orbit[4],atlas[4],sunMap[4],pad[4];
    struct Impact {float x,z,radius,life;} impacts[maxSides]{};
    float paint[4]{},weather[4]{},sunlight[4]{},livery[4]{};
    float lightRay[4]{.57f,.39f,0,0},fieldOptions[4]{};
    float lamps[10][4]{};
};
static_assert(sizeof(FrameParams)%16==0);
// Give the visible ground the full resolution of the existing light map.
// A texel-aligned origin keeps contact shadows steady during camera pans.
static FrameParams frameParams(const Game& g,const View& v,float time,bool menu){
    float cx=fabsf(v.right.x),cz=fabsf(v.right.z);
    float x=v.span*.5f,z=(v.h*.5f/v.scale()+fabsf(v.offset())+11*v.up)/v.pitch;
    float w=min(cx*x+cz*z,g.nav.W*.5f)+12,h=min(cz*x+cx*z,g.nav.H*.5f)+12;
    auto snap=[](float p,float half,float limit){
        float u=half/1024.f;
        return roundf(clamp(p,half-12,limit+12-half)/u)*u;
    };
    V home=g.nav.home(0);
    return {{v.center.x,v.center.z,v.span,v.h/v.scale()},
        {v.pitch,v.up,time,float(menu)},{v.right.x,v.right.z,v.offset(),0},
        {float(g.nav.W),float(g.nav.H),float(g.nav.biome()),g.nav.scale},
        {snap(v.center.x,w,float(g.nav.W)),snap(v.center.z,h,float(g.nav.H)),w,h},
        {home.x,home.z,g.stationary?5.8f:3.84f,menu?.094f*sinf(time*.67f):0}};
}
struct Asset {
    const BYTE* data; UINT size;
    Asset(WORD id){
        HRSRC ref=FindResourceW(nullptr,MAKEINTRESOURCEW(id),MAKEINTRESOURCEW(10));
        if(!ref)throw std::runtime_error("Missing embedded resource");
        size=SizeofResource(nullptr,ref);
        data=(const BYTE*)LockResource(LoadResource(nullptr,ref));
    }
};
static ComPtr<ID3DBlob> compile(const char* entry,const char* profile){
    Asset src(102);
    ComPtr<ID3DBlob> code,err;
    HRESULT hr=D3DCompile(src.data,src.size,"world.hlsl",nullptr,nullptr,entry,profile,D3DCOMPILE_OPTIMIZATION_LEVEL3,0,&code,&err);
    if(FAILED(hr)&&err)throw std::runtime_error((char*)err->GetBufferPointer());
    check(hr);return code;
}
void Renderer::init(HWND window,Game& g){
    DXGI_SWAP_CHAIN_DESC desc{};
    desc.BufferDesc.Format=DXGI_FORMAT_B8G8R8A8_UNORM;
    desc.SampleDesc.Count=1;desc.BufferUsage=DXGI_USAGE_RENDER_TARGET_OUTPUT;desc.BufferCount=2;
    desc.OutputWindow=window;desc.Windowed=TRUE;desc.SwapEffect=DXGI_SWAP_EFFECT_DISCARD;
    // Prefer the dedicated graphics processor on hybrid laptops. The
    // normal adapter and software paths also cover systems without DXGI 1.6.
    auto create=[&](IDXGIAdapter* adapter,D3D_DRIVER_TYPE mode){
        D3D_FEATURE_LEVEL required=D3D_FEATURE_LEVEL_11_0;
        return D3D11CreateDeviceAndSwapChain(adapter,mode,nullptr,D3D11_CREATE_DEVICE_BGRA_SUPPORT,
            &required,1,D3D11_SDK_VERSION,&desc,swap.ReleaseAndGetAddressOf(),device.ReleaseAndGetAddressOf(),
            nullptr,ctx.ReleaseAndGetAddressOf());
    };
    ComPtr<IDXGIFactory6> adapters;
    ComPtr<IDXGIAdapter1> preferred;
    if(SUCCEEDED(CreateDXGIFactory1(IID_PPV_ARGS(&adapters)))&&
       SUCCEEDED(adapters->EnumAdapterByGpuPreference(0,DXGI_GPU_PREFERENCE_HIGH_PERFORMANCE,IID_PPV_ARGS(&preferred))))
        create(preferred.Get(),D3D_DRIVER_TYPE_UNKNOWN);
    if(!device&&FAILED(create(nullptr,D3D_DRIVER_TYPE_HARDWARE))){
        check(create(nullptr,D3D_DRIVER_TYPE_WARP));software=true;
    }
    UINT levels=0;
    device->CheckMultisampleQualityLevels(desc.BufferDesc.Format,4,&levels);
    if(!levels||software)maxSamples=1;
    levels=0;device->CheckMultisampleQualityLevels(desc.BufferDesc.Format,2,&levels);
    if(!levels||software)balancedSamples=1;
    samples=balancedSamples;
    ComPtr<IDXGIFactory> parent;
    check(swap->GetParent(IID_PPV_ARGS(&parent)));
    parent->MakeWindowAssociation(window,DXGI_MWA_NO_ALT_ENTER);
    check(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED,factory.GetAddressOf()));
    check(DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED,__uuidof(IDWriteFactory),
        reinterpret_cast<IUnknown**>(fonts.GetAddressOf())));
    auto v=compile("normalVS","vs_5_0"),shadowCode=compile("shadowVS","vs_5_0"),p=compile("mainPS","ps_5_0");
    check(device->CreateVertexShader(v->GetBufferPointer(),v->GetBufferSize(),nullptr,&vs));
    check(device->CreateVertexShader(shadowCode->GetBufferPointer(),shadowCode->GetBufferSize(),nullptr,&light));
    check(device->CreatePixelShader(p->GetBufferPointer(),p->GetBufferSize(),nullptr,&ps));
    auto bv=compile("burstVS","vs_5_0"),bp=compile("burstPS","ps_5_0");
    check(device->CreateVertexShader(bv->GetBufferPointer(),bv->GetBufferSize(),nullptr,&burstVS));
    check(device->CreatePixelShader(bp->GetBufferPointer(),bp->GetBufferSize(),nullptr,&burstPS));
    D3D11_INPUT_ELEMENT_DESC elements[]={
        {"POSITION",0,DXGI_FORMAT_R32G32B32_FLOAT,0,0,D3D11_INPUT_PER_VERTEX_DATA,0},
        {"NORMAL",0,DXGI_FORMAT_R32G32B32_FLOAT,0,12,D3D11_INPUT_PER_VERTEX_DATA,0},
        {"COLOR",0,DXGI_FORMAT_R32G32B32A32_FLOAT,0,24,D3D11_INPUT_PER_VERTEX_DATA,0},
        {"BASE",0,DXGI_FORMAT_R32G32B32A32_FLOAT,1,0,D3D11_INPUT_PER_INSTANCE_DATA,1},
        {"ROT",0,DXGI_FORMAT_R32G32B32A32_FLOAT,1,16,D3D11_INPUT_PER_INSTANCE_DATA,1},
        {"INFO",0,DXGI_FORMAT_R32G32B32A32_FLOAT,1,32,D3D11_INPUT_PER_INSTANCE_DATA,1}};
    check(device->CreateInputLayout(elements,6,v->GetBufferPointer(),v->GetBufferSize(),&input));
    D3D11_RASTERIZER_DESC rs{};rs.FillMode=D3D11_FILL_SOLID;rs.CullMode=D3D11_CULL_NONE;
    rs.DepthClipEnable=TRUE;rs.MultisampleEnable=TRUE;
    check(device->CreateRasterizerState(&rs,&raster));
    D3D11_BLEND_DESC blend{};
    auto& target=blend.RenderTarget[0];
    target.BlendEnable=TRUE;
    target.SrcBlend=D3D11_BLEND_SRC_ALPHA;target.DestBlend=D3D11_BLEND_INV_SRC_ALPHA;
    target.BlendOp=target.BlendOpAlpha=D3D11_BLEND_OP_ADD;
    target.SrcBlendAlpha=D3D11_BLEND_ONE;target.DestBlendAlpha=D3D11_BLEND_ZERO;
    target.RenderTargetWriteMask=D3D11_COLOR_WRITE_ENABLE_ALL;
    check(device->CreateBlendState(&blend,&translucent));
    // Premultiplied smoke can occlude what's behind it. Sparks and light
    // can add radiance without dimming the underlying surface.
    target.SrcBlend=D3D11_BLEND_ONE;
    check(device->CreateBlendState(&blend,&emissive));
    D3D11_DEPTH_STENCIL_DESC glass{};
    glass.DepthEnable=TRUE;glass.DepthWriteMask=D3D11_DEPTH_WRITE_MASK_ZERO;
    glass.DepthFunc=D3D11_COMPARISON_LESS_EQUAL;
    check(device->CreateDepthStencilState(&glass,&readDepth));
    D3D11_BUFFER_DESC b{};b.ByteWidth=sizeof(FrameParams);b.BindFlags=D3D11_BIND_CONSTANT_BUFFER;
    check(device->CreateBuffer(&b,nullptr,&params));
    D3D11_TEXTURE2D_DESC d{};
    d.Width=d.Height=2048;d.MipLevels=d.ArraySize=d.SampleDesc.Count=1;
    d.Format=DXGI_FORMAT_R32_TYPELESS;d.BindFlags=D3D11_BIND_DEPTH_STENCIL|D3D11_BIND_SHADER_RESOURCE;
    ComPtr<ID3D11Texture2D> image;check(device->CreateTexture2D(&d,nullptr,&image));
    D3D11_DEPTH_STENCIL_VIEW_DESC ds{};ds.Format=DXGI_FORMAT_D32_FLOAT;ds.ViewDimension=D3D11_DSV_DIMENSION_TEXTURE2D;
    check(device->CreateDepthStencilView(image.Get(),&ds,&shadow));
    D3D11_SHADER_RESOURCE_VIEW_DESC sr{};sr.Format=DXGI_FORMAT_R32_FLOAT;
    sr.ViewDimension=D3D11_SRV_DIMENSION_TEXTURE2D;sr.Texture2D.MipLevels=1;
    check(device->CreateShaderResourceView(image.Get(),&sr,&shadowTex));
    D3D11_SAMPLER_DESC sm{};sm.Filter=D3D11_FILTER_COMPARISON_MIN_MAG_LINEAR_MIP_POINT;
    sm.AddressU=sm.AddressV=sm.AddressW=D3D11_TEXTURE_ADDRESS_CLAMP;
    sm.ComparisonFunc=D3D11_COMPARISON_LESS_EQUAL;sm.MaxLOD=D3D11_FLOAT32_MAX;
    check(device->CreateSamplerState(&sm,&sample));
    bake(g);
}
static Instance instance(int k,V p,float y,float s=1,float angle=0,int side=-1,float flash=0,float progress=1,bool moving=false){
    return {p.x,y,p.z,s,cosf(angle),sinf(angle),float(side),flash,float(k),progress,float(moving),0};
}
static int modelSlot(Kind kind,bool experimental){
    if(!experimental)return kind;
    if(kind==Factory)return Renderer::Experimental;
    if(kind==Tank)return Renderer::Experimental+1;
    if(kind==Arty)return Renderer::Experimental+2;
    return kind;
}
static float modelHeight(const Landscape& nav,const Entity& e,float t){
    float y=nav.height(e.p)+airY(e.k);
    if(e.plane()||e.k==Raider||e.k==Engineer||e.k==ShieldPack||e.k==Sweeper)y+=.17f+.094f*sinf(t*2.6f+e.id);
    if(e.type().domain==Sea)y+=.061f*sinf(t*1.88f+e.id);
    return y;
}
static Instance deckAircraft(const Entity& plane,const Entity& ship,int slot,float height,float flightY){
    // The port runway in create_library.py turns 0.125 radians after export to XZ.
    float angle=ship.face+.125f;
    V center=ship.p-unit(ship.face)*3.94f;
    V berth=center+perp(unit(angle))*((slot-(deckCapacity-1)*.5f)*5.5f);
    // Keep each wingspan inside the white lines and its lowest point on the paint.
    struct Fit {float scale,bottom;};
    static constexpr Fit fit[]={{.78f,.10f},{.51f,-.22f},{.56f,.124f},{.43f,.11f}};
    auto [scale,bottom]=plane.k==Phantom?Fit{.69f,.11f}:plane.k==Valkyrie?Fit{.51f,-.18f}:fit[plane.k-Jet];
    float deckY=height+4.32f-scale*bottom;
    if(plane.carrier)return instance(plane.k,berth,deckY,scale,angle,ship.side);

    // Game::walk transfers the plane at the hull radius. Arc over the hull
    // and ease into the same berth on final approach.
    float d=dist(plane.p,ship.p)-ship.type().size;
    float f=clamp(d/16.f,0.f,1.f);
    f=f*f*(3-2*f);
    V p=berth+(plane.p-berth)*f;
    float y=deckY+(flightY-deckY)*f+20*f*(1-f);
    float a=angle+remainderf(plane.face-angle,pi*2)*f;
    return instance(plane.k,p,y,scale+(1-scale)*f,a,plane.side,plane.hit/.13f,1,plane.moving);
}
// Drones share their parent's visibility and lifetime. They are batched as
// miniatures, with no new contacts, health bars or simulation entities.
template<class Add>
static void escorts(Add add,const Landscape& nav,const Entity& e,float y,float time){
    int n=e.droneLimit();
    for(int j=0;j<min(n,e.drones);++j){
        float angle=2*pi*j/n+e.id*.73f+time*(e.k==Kraken?.54f:1.12f);
        V dir=unit(angle);
        if(e.k==Kraken){
            V p=e.p+dir*4.23f;
            if(nav.coast(p)>0)p=e.p+dir*3.43f;
            if(nav.coast(p)<=0)add(instance(Sub,p,.05f,.29f,angle+pi,e.side));
        }else{
            bool scout=e.k==Sweeper;
            V p=e.p+dir*(scout?2.6f:4.48f+.61f*(j%2));
            float h=y+(scout?2.47f:.47f)+.29f*sinf(3*angle);
            add(instance(scout?Gunship:Jet,p,h,scout?.25f:.32f,angle+pi,e.side));
        }
    }
}
static void domeMesh(vector<Vertex>& mesh){
    // Shared local coordinates on a curved shell. The base extends below a slope.
    auto sample=[](int i,int j){
        float a=2*pi*i/56,b=pi*.5f*j/14;
        float x=cosf(a)*cosf(b),z=sinf(a)*cosf(b),y=sinf(b);
        return Vertex{x,.52f*y,z,x,y,z,x,y,z,-2};
    };
    for(int j=-2;j<14;j++)for(int i=0;i<56;i++){
        auto a=sample(i,j),b=sample(i+1,j),c=sample(i,j+1),d=sample(i+1,j+1);
        mesh.insert(mesh.end(),{a,b,c,c,b,d});
    }
}
// The frontier meshes use strips. Duplicating the two ends of each row
// connects it to the next with zero-area triangles, including cropped draws.
static UINT stripRow(int width,int step){return 2*(width/step+2);}
static void frontierGround(vector<Vertex>& data,const vector<Vertex>& ground,int w,int h){
    for(int step:{1,2}){
        for(int z=0;z<h;z+=step){
            int row=z*(w+1),next=(z+step)*(w+1);
            data.push_back(ground[row]);
            for(int x=0;x<=w;x+=step){
                data.push_back(ground[row+x]);
                data.push_back(ground[next+x]);
            }
            data.push_back(ground[next+w]);
        }
    }
}
// Side -2 tells the shader to buckle and darken the mesh. Only the rocks
// around a base are permanent. A restored building must lose its ruin.
static Instance derelict(Kind k,V p,float y,float scale,float yaw,float damage){
    auto o=instance(k,p,y,scale,yaw,-2);
    o.value=damage;
    return o;
}
#include "living_render.h"
static void outpostDebris(vector<Instance>& scene,const Game& g){
    float yaw=.34f;
    for(auto& b:g.beacons){
        if(g.nav.coast(b.p)<=0)continue;
        for(int j=0;j<17;++j){
            float a=yaw+j*2.8f;
            V p=b.p+unit(a)*(7.4f+.91f*(j%6));
            if(g.nav.coast(p)>0)
                scene.push_back(derelict(Rock,p,g.nav.height(p)-.18f,.55f+.13f*(j%5),a,.34f));
        }
        yaw+=1.19f;
    }
}
void Renderer::bake(Game& g){
    terrainTime=-1;
    // Rebuild immutable geometry only when the selected map changes.
    const auto& area=g.nav;
    Asset bin(101);
    if(bin.size<4||memcmp(bin.data,"ABN1",4))throw std::runtime_error("Invalid mesh file");
    auto ptr=bin.data+4,end=bin.data+bin.size;
    const int w=area.W+24,h=area.H+24;
    size_t landCount=area.frontier()?stripRow(w,1)*h+stripRow(w,2)*(h/2):w*h*6;
    vector<Vertex> data;
    // The external ABN1 roster ends at Barge. Append the native meshes
    // without changing its indices, the terrain slot or the shield pass.
    using Models=flagship_mesh::Reinforcements;
    static constexpr void (Models::*generators[])()={
        &Models::crawler,&Models::wing,&Models::vanguard,&Models::mole,&Models::salvager,&Models::fortress,
        &Models::kraken,&Models::ghost,&Models::landingShip,&Models::sweeper,
        &Models::phantom,&Models::valkyrie,&Models::swarm,&Models::eclipse
    };
    static_assert(Behemoth==Barge+1&&std::size(generators)==MeshCount-Behemoth);
    static_assert(Sub==6&&Kraken==46&&GhostSub==47,"Update the submerged tint in world.hlsl");
    Models native;
    for(int k=Behemoth;k<MeshCount;++k){
        UINT start=UINT(native.vertices.size());
        (native.*generators[k-Behemoth])();
        piece[k]={start,UINT(native.vertices.size())-start};
    }
    data.reserve(bin.size/sizeof(Vertex));
    for(int k=0;k<=Barge;++k){
        if(end-ptr<4)throw std::runtime_error("Missing mesh");
        UINT n;memcpy(&n,ptr,4);ptr+=4;
        if(n==0||n%3||n>(end-ptr)/sizeof(Vertex))throw std::runtime_error("Broken mesh");
        piece[k]={UINT(data.size()),n};
        auto start=data.size();data.resize(start+n);
        memcpy(data.data()+start,ptr,n*sizeof(Vertex));ptr+=n*sizeof(Vertex);
    }
    if(ptr!=end)throw std::runtime_error("Unexpected mesh data");
    // One immutable variant per experimental model. Copy each chassis once
    // so even a full battery draws as one instanced batch in both passes.
    flagship_mesh::ExperimentalKit kit;
    auto variant=[&](Kind chassis,auto generate){
        Piece origin=piece[chassis];
        UINT start=UINT(data.size());
        data.resize(data.size()+origin.count);
        std::copy_n(data.begin()+origin.start,origin.count,data.begin()+start);
        kit.vertices.clear();
        (kit.*generate)();
        data.insert(data.end(),kit.vertices.begin(),kit.vertices.end());
        piece[modelSlot(chassis,true)]={start,UINT(data.size())-start};
    };
    variant(Factory,&flagship_mesh::ExperimentalKit::foundry);
    variant(Tank,&flagship_mesh::ExperimentalKit::bastion);
    variant(Arty,&flagship_mesh::ExperimentalKit::skyfall);
    fieldMeshes(data,piece);
    data.reserve(data.size()+native.vertices.size()+landCount+56*16*6);
    for(int k=Behemoth;k<MeshCount;++k)piece[k].start+=UINT(data.size());
    data.insert(data.end(),native.vertices.begin(),native.vertices.end());
    std::mt19937 gen(147+area.seed);
    auto rnd=[&](){return gen()/4294967296.f;};
    piece[MeshCount].start=UINT(data.size());
    const int stride=area.W+25;
    vector<Vertex> ground(stride*(area.H+25));
    for(int z=-12;z<=area.H+12;++z)for(int x=-12;x<=area.W+12;++x){
        V p{float(x),float(z)};
        float coast=area.coast(p),y=area.height(p);
        auto& v=ground[(z+12)*stride+x+12];
        v={p.x,y,p.z,0,0,0,coast,area.frontier()?rnd():0,float(area.reef(p)),-1};
        for(int dz:{-1,0})for(int dx:{-1,0}){
            auto tile=area.tiles[area.cell(p+V{float(dx),float(dz)})];
            if(tile==Surface::Road)v.nx+=.25f;
            if(tile==Surface::Ridge)v.ny+=.25f;
            if(tile==Surface::Marsh||tile==Surface::Salt||tile==Surface::Reeds)v.nz+=.25f;
        }
    }
    if(area.frontier())frontierGround(data,ground,w,h);
    else for(int z=-12;z<area.H+12;++z)for(int x=-12;x<area.W+12;++x){
        int a=(z+12)*stride+x+12;
        for(int i:{a,a+1,a+stride,a+stride,a+1,a+stride+1}){
            auto vertex=ground[i];vertex.g=rnd();data.push_back(vertex);
        }
    }
    piece[MeshCount].count=UINT(data.size())-piece[MeshCount].start;
    piece[Dome].start=UINT(data.size());
    domeMesh(data);piece[Dome].count=UINT(data.size())-piece[Dome].start;
    D3D11_BUFFER_DESC bd{};bd.ByteWidth=UINT(data.size()*sizeof(Vertex));bd.Usage=D3D11_USAGE_IMMUTABLE;
    bd.BindFlags=D3D11_BIND_VERTEX_BUFFER;
    D3D11_SUBRESOURCE_DATA sub{data.data(),0,0};check(device->CreateBuffer(&bd,&sub,vertices.ReleaseAndGetAddressOf()));
    bakeScenery(g);
}
void Renderer::bakeScenery(const Game& g){
    // The selected outposts change the clearings and ruins, but not the terrain mesh.
    terrainTime=-1;
    scenery.clear();
    const auto& area=g.nav;
    for(const auto& prop:g.scenery){
        auto o=instance(prop.k,prop.p,area.height(prop.p)-.075f,prop.size,prop.yaw);
        o.value=prop.k==Rock?1.f:-1.f;
        scenery.push_back(o);
    }
    if(area.frontier())outpostDebris(scenery,g);
    std::stable_sort(scenery.begin(),scenery.end(),[](const Instance& a,const Instance& b){return a.z<b.z;});
}
void Renderer::resize(UINT w,UINT h,View& v){
    UINT desired=quality==0?1:quality==1?balancedSamples:maxSamples;
    if(!w||!h||(width==w&&heightPx==h&&samples==desired))return;
    samples=desired;
    overviewTerrain.Reset();terrainTime=-1;
    for(auto& thumb:thumbnails)thumb.Reset();
    for(auto& preview:previews)preview.Reset();
    for(auto& thumb:colossalThumbs)thumb.Reset();
    for(auto& preview:colossalPreviews)preview.Reset();
    ctx->ClearState();ui.Reset();ink.Reset();map.Reset();frame.Reset();color.Reset();rtv.Reset();mapTarget.Reset();depth.Reset();
    width=w;heightPx=h;
    check(swap->ResizeBuffers(0,w,h,DXGI_FORMAT_UNKNOWN,0));
    check(swap->GetBuffer(0,IID_PPV_ARGS(&frame)));
    check(device->CreateRenderTargetView(frame.Get(),nullptr,&mapTarget));
    D3D11_TEXTURE2D_DESC desc{};frame->GetDesc(&desc);
    desc.SampleDesc.Count=samples;
    desc.BindFlags=D3D11_BIND_RENDER_TARGET;
    check(device->CreateTexture2D(&desc,nullptr,&color));
    check(device->CreateRenderTargetView(color.Get(),nullptr,&rtv));
    desc.Format=DXGI_FORMAT_D24_UNORM_S8_UINT;desc.BindFlags=D3D11_BIND_DEPTH_STENCIL;
    ComPtr<ID3D11Texture2D> d;
    check(device->CreateTexture2D(&desc,nullptr,&d));
    check(device->CreateDepthStencilView(d.Get(),nullptr,&depth));
    ComPtr<IDXGISurface> surface;check(frame.As(&surface));
    bool overview=v.overview();
    dpi=clamp(min(w/1310.f,h/750.f),.65f,2.4f);v.w=w/dpi;v.h=h/dpi;
    if(overview){v.targetSpan=0;v.span=v.maxSpan();}
    v.adjust();
    auto fmt=D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM,D2D1_ALPHA_MODE_IGNORE);
    auto props=D2D1::RenderTargetProperties(D2D1_RENDER_TARGET_TYPE_DEFAULT,fmt,dpi*96,dpi*96);
    check(factory->CreateDxgiSurfaceRenderTarget(surface.Get(),&props,&ui));
    check(ui->CreateSolidColorBrush(D2D1::ColorF(0xffffff),&ink));
    bakeMap(v.area);
}
// Sample the same coast, roads and terrain as the live minimap without
// constructing navigation, scenery or a game for every map in the browser.
static ComPtr<ID2D1Bitmap> terrainBitmap(ID2D1RenderTarget& ui,const Landscape& area,int w,int h){
    auto fmt=D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM,D2D1_ALPHA_MODE_IGNORE);
    vector<unsigned> pixels(w*h);
    for(int i=0;i<w*h;++i){
        V p{(i%w+.5f)*area.W/w,(i/w+.5f)*area.H/h};
        float c=area.coast(p);
        if(area.biome()>=3){
            // Index by Surface, in the same order as the navigation rules.
            static constexpr unsigned rust[]={0xffad6843,0xffecc18b,0xff713c31,0xff627659,0xff4bbbb6,0xff12546c,0xffeae2d1,0xff1c5746};
            static constexpr unsigned delta[]={0xff498857,0xffd5b580,0xff8c9573,0xff1c5746,0xff26a89a,0xff104966,0xffeae2d1,0xff1c5746};
            int tile=int(area.surface(p,c));
            pixels[i]=area.biome()==3?rust[tile]:delta[tile];
            if(c>=0&&c<1.5f)pixels[i]=0xffded3aa;
            continue;
        }
        bool snow=area.biome()==2;
        switch(area.surface(p,c)){
        case Surface::Water:pixels[i]=0xff113b54;break;
        case Surface::Shoal:pixels[i]=0xff20758b;break;
        case Surface::Road:pixels[i]=0xffb39368;break;
        case Surface::Ridge:pixels[i]=snow?0xffc4d3db:0xff87928a;break;
        case Surface::Marsh:pixels[i]=0xff2a5750;break;
        default:pixels[i]=c<1.5?0xffb3aa83:snow?0xff718b93:0xff50735d;
        }
    }
    ComPtr<ID2D1Bitmap> result;
    check(ui.CreateBitmap(D2D1::SizeU(w,h),pixels.data(),w*4,D2D1::BitmapProperties(fmt),&result));
    return result;
}
void Renderer::bakeMap(const Landscape& area){
    map=terrainBitmap(*ui.Get(),area,area.colossal?512:area.W,area.colossal?512:area.H);
}
ID2D1Bitmap* Renderer::mapPreview(MapId id,bool large,bool giant){
    auto& bitmap=(giant?(large?colossalPreviews:colossalThumbs):(large?previews:thumbnails))[int(id)];
    if(!bitmap)bitmap=terrainBitmap(*ui.Get(),Landscape(id,0,giant),large?352:80,giant?(large?352:80):(large?220:50));
    return bitmap.Get();
}

void Renderer::reserveInstances(size_t needed){
    if(needed<=instanceCapacity)return;
    instanceCapacity=needed+needed/2;
    D3D11_BUFFER_DESC desc{};
    desc.ByteWidth=UINT(sizeof(Instance)*instanceCapacity);
    desc.Usage=D3D11_USAGE_DYNAMIC;desc.BindFlags=D3D11_BIND_VERTEX_BUFFER;
    desc.CPUAccessFlags=D3D11_CPU_ACCESS_WRITE;
    check(device->CreateBuffer(&desc,nullptr,instances.ReleaseAndGetAddressOf()));
}
void Renderer::bindGeometry(){
    ctx->IASetInputLayout(input.Get());
    ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    UINT strides[]={sizeof(Vertex),sizeof(Instance)},offsets[]={0,0};
    ID3D11Buffer* buffers[]={vertices.Get(),instances.Get()};
    ctx->IASetVertexBuffers(0,2,buffers,strides,offsets);
    ctx->VSSetConstantBuffers(0,1,params.GetAddressOf());
    ctx->PSSetConstantBuffers(0,1,params.GetAddressOf());
    ctx->RSSetState(raster.Get());
}
void Renderer::drawBursts(const Game& g,const View& v,bool overview,float partial){
    if(!v.intro)for(const auto& f:g.fx)if(f.burst)bursts::emit(particles,g.nav,v,f,partial,reducedMotion);
    if(particles.empty())return;
    reserveInstances(particles.size());
    D3D11_MAPPED_SUBRESOURCE mapped{};
    check(ctx->Map(instances.Get(),0,D3D11_MAP_WRITE_DISCARD,0,&mapped));
    memcpy(mapped.pData,particles.data(),particles.size()*sizeof(Instance));
    ctx->Unmap(instances.Get(),0);
    bindGeometry();
    // Local views use scene depth. On the full map, composite directly
    // onto the resolved terrain so no transient effect enters the cache.
    if(overview)ctx->OMSetRenderTargets(1,mapTarget.GetAddressOf(),nullptr);
    D3D11_VIEWPORT vp{0,0,float(width),float(heightPx),0,1};
    ctx->RSSetViewports(1,&vp);
    ctx->VSSetShader(burstVS.Get(),nullptr,0);
    ctx->PSSetShader(burstPS.Get(),nullptr,0);
    ctx->OMSetBlendState(emissive.Get(),nullptr,~0u);
    ctx->OMSetDepthStencilState(readDepth.Get(),0);
    ctx->DrawInstanced(6,UINT(particles.size()),0,0);
    ctx->OMSetDepthStencilState(nullptr,0);
    ctx->OMSetBlendState(nullptr,nullptr,~0u);
    if(overview)ctx->OMSetRenderTargets(0,nullptr,nullptr);
}
void Renderer::draw(Game& g,const View& v,float t,bool menu,const Layout& preview,bool valid,float partial){
    // Only the fixed, north-up overview reuses terrain.
    bool overview=!menu&&preview.empty()&&v.overview();
    particles.clear();
    float animation=reducedMotion||overview?0.f:t;
    FrameParams constants=frameParams(g,v,animation,menu);
    constants.fieldOptions[0]=float(quality);
    constants.fieldOptions[1]=contrast?1.f:0.f;
    if(g.career.paint&&!contrast){
        unsigned rgb=paintColor[clamp(g.career.paint,0,paintCount-1)];
        for(int i=0;i<3;++i)constants.paint[i]=((rgb>>(16-8*i))&255)/255.f;
        constants.paint[3]=1;
        if(g.career.paint>=6)constants.fieldOptions[2]=float(g.career.paint-5);
    }
    if(!v.overview()&&!menu){
        // Match time controls the light, including after loading a checkpoint.
        // Both twilight bands fade to zero before the sun switches sides.
        auto climate=g.career.climate(g.ticks,g.nav.seed);
        float altitude=g.career.sunAltitude(g.time+partial);
        float night=1-bursts::ramp(altitude,-.75f,.04f);
        float low=1-bursts::ramp(fabsf(altitude-.08f),.06f,.65f);
        bool dawn=g.career.lightMode==3||(g.career.lightMode==cycling&&
            fmodf(g.time+partial,solarSeconds)>solarSeconds*.5f);
        constants.sunlight[0]=night;
        constants.sunlight[1]=low;
        constants.sunlight[2]=float(g.career.planet);
        constants.sunlight[3]=dawn?1.f:0.f;
        // Project longer shadows to the west at dawn and to the east at sunset.
        constants.lightRay[0]=.57f+low*(dawn?-1.98f:.91f);
        constants.lightRay[1]=.39f+.22f*night+.21f*low;
        constants.lightRay[2]=reducedMotion?0.f:g.time+partial;
        constants.lightRay[3]=float(g.nav.seed%97);
        if(g.career.enabled&&g.career.faction){
            constexpr unsigned colors[]={0,0xe57c51,0x4bdccf,0xffcb62,0xbe91ff,0xb9ed6a};
            static_assert(int(std::size(colors))==factionCount+1);
            unsigned rgb=colors[clamp(g.career.faction,0,factionCount)];
            for(int i=0;i<3;++i)constants.livery[i]=((rgb>>(16-8*i))&255)/255.f;
            constants.livery[3]=1;
        }
        int sky=climate.sky;
        if(sky){
            // Ease daylight through the front, using match time even at 3x.
            float seconds=(g.ticks%(weatherCycle*ticksPerSecond))*dt;
            constants.weather[0]=float(sky);
            constants.weather[1]=g.career.weatherMode()==cycling?
                bursts::ramp(min(seconds-clearSeconds,weatherCycle-seconds),0,3):1.f;
            constants.weather[2]=reducedMotion?0.f:1.f;
            constants.weather[3]=dpi;
        }
    }
    int n=0;
    if(!overview&&!menu&&!reducedMotion)for(const auto& f:g.fx)if(f.burst&&f.nuclear&&n<maxSides){
        constants.impacts[n++]={f.a.x,f.a.z,f.y2,1-f.age(partial)};
    }
    constants.orbit[3]=float(n);
    if(!menu&&!overview&&constants.sunlight[0]>0)
        fieldLighting(constants,g,v,observer,reducedMotion,partial);
    ctx->UpdateSubresource(params.Get(),0,nullptr,&constants,0,0);
    if(overview&&overviewTerrain&&terrainTime>=0&&t>=terrainTime&&t-terrainTime<.6f){
        ctx->CopyResource(frame.Get(),overviewTerrain.Get());
        drawBursts(g,v,true,partial);
        return;
    }
    for(auto& a:batches)a.clear();
    auto add=[&](Instance obj){
        V pixel=v.screen({obj.x,obj.z},obj.y);
        float margin=(obj.kind==Leviathan?21.f:obj.kind==Dome?obj.scale+4.f:obj.kind>=Experimental?11.f:8.f)*v.scale();
        if(pixel.x<=-margin||pixel.x>=v.w+margin||pixel.z<=-margin||pixel.z>=v.h+margin)return false;
        batches[int(obj.kind)].push_back(obj);
        return true;
    };
    if(menu&&homeScene&&!reducedMotion){
        // A separate, decorative flight. Keep the formation above the home
        // screen title and out of the simulation and the strategic overview.
        float progress=fmodf(t,18.f)/5.f;
        if(progress<1){
            float scale=min(.031f*v.span,.052f*v.h/v.scale()),alt=5.6f;
            float across=(progress*1.55f-.7f)*v.span;
            float ahead=(-.33f*v.h/v.scale()-.094f*across+alt*v.up)/v.pitch;
            V lead=v.center+v.right*across+perp(v.right)*ahead;
            float heading=atan2f(v.right.z,v.right.x)+pi*.5f-atanf(.094f/v.pitch);
            for(int slot:{-1,0,1}){
                V p=lead+(perp(unit(heading))*(slot?4.1f:0.f)+unit(heading)*(slot*3.18f))*scale;
                if(add(instance(Jet,p,alt,scale,heading,0)))
                    bursts::exhaust(particles,v,Jet,p,alt,heading,scale,t);
            }
        }
    }
    // Only visit the trees, rocks and ruins inside the camera's row range.
    const float extent=v.span*.5f*fabsf(v.right.z)+
        (v.h*.5f/v.scale()+fabsf(v.offset())+(g.nav.colossal?14:5)*v.up)*fabsf(v.right.x)/v.pitch;
    float rowsInView=extent+21.f/v.pitch;
    auto begin=std::lower_bound(scenery.begin(),scenery.end(),v.center.z-rowsInView,
        [](const Instance& obj,float z){return obj.z<z;});
    const float sceneScale=v.scale();
    const float minPixels=quality==0?3.4f:1.65f;
    for(auto i=begin;i!=scenery.end()&&i->z<=v.center.z+rowsInView;++i){
        auto& o=*i;
        if(g.nav.frontier()&&o.side>=-1&&o.scale*sceneScale<minPixels)continue;
        if(!g.cover[g.nav.cell({o.x,o.z})].cleared)add(o);
    }
    batches[MeshCount].push_back(instance(MeshCount,{},0));
    if(!overview)for(auto& b:g.beacons)add(instance(Relay,b.p,g.nav.height(b.p),1,0,b.owner));
    if(!overview&&!menu)for(auto& tile:g.pulses){
        float y=g.nav.height(tile.p)+.06f;
        if(tile.water){
            if(!reducedMotion)y+=.045f*sinf(animation*2.2f+tile.p.x);
            add(instance(Pontoon,tile.p,y,.38f,0,tile.side));
            y+=.14f;
        }
        add(instance(Relay,tile.p,y,.48f,pi*.25f,tile.side));
    }
    if(!overview)for(V p:g.seams){
        bool free=true;
        for(const auto& e:g.all)if(e.k==Mine&&e.active()&&sq(e.p-p)<1&&(observer<0||e.side==observer||g.seen(e,observer)==2)){
            free=false;break;
        }
        if(free)add(instance(Ore,p,g.nav.height(p)));
    }
    bool detail=v.scale()>=(quality==2?6.3f:10.4f);
    if(!overview){
        for(const auto& r:g.recovery.ruins)if(!r.claimed)
            add(derelict(r.k,r.p,g.nav.height(r.p)-.18f,r.scale,r.yaw,r.damage));
        if(!menu&&detail)for(const auto& w:g.recovery.wrecks)if(g.recovery.visible(g,w))
            add(derelict(w.k,w.p,g.nav.height(w.p),flagship(w.k)?.48f:.81f,w.id*2.4f,.55f));
    }
    if(!menu&&!overview){
        fieldEffects(add,particles,g,v,observer,reducedMotion,partial);
        for(const auto& scar:g.space.scars){
            float age=(g.ticks-scar.born)*dt;
            V p=scar.p;
            if(scar.radius<=0||age<0||age>=120||p.x<0||p.z<0||p.x>=g.nav.W||p.z>=g.nav.H)continue;
            bursts::Burst ash{particles,p,g.nav.height(p)+.075f,scar.radius,age,0};
            ash.add(bursts::Scorch,{},0,1,1,{p.x,p.z,1-bursts::ramp(age,0,12)},
                    .79f*(1-bursts::ramp(age,75,120)));
        }
        for(int side=0;side<g.players;++side){
            const auto& port=g.space.ports[side];
            if(port.shieldUntil>g.ticks&&port.shieldPost>=0&&port.shieldPost<int(g.beacons.size())&&v.span<165){
                V p=g.beacons[port.shieldPost].p;
                auto field=instance(Dome,p,g.nav.height(p),SpacePort::radius,0,side);
                field.value=2; // Distinguish the orbital curtain from a local shield.
                add(field);
            }
            if(!side&&!reducedMotion&&port.post>=0&&port.post<int(g.beacons.size())){
                V p=g.beacons[port.post].p;
                float eta=port.remaining*dt-partial;
                bursts::Burst pad{particles,p,g.nav.height(p)+.14f,1,g.time,0};
                pad.add(bursts::Ring,{},0,5,5,bursts::gold,.49f);
                if(eta<3){
                    float height=1.05f+eta*eta;
                    pad.add(bursts::Glow,{},height+.9f,.72f,2.35f,bursts::ice,.95f);
                    pad.add(bursts::Glow,{},height,1.27f,.74f,bursts::hot,.9f);
                }
            }
        }
    }
    if(!overview)for(auto& e:g.all)if(e.active()&&(observer<0||e.side==observer||g.seen(e,observer)==2)){
        if(!menu&&!detail&&trainedUnit(e.k)&&!flagship(e.k)&&!e.experimental)continue;
        if(!menu&&!e.side&&deckPlane(e.k)&&e.inbound())continue; // Draw with the flagship below.
        float y=modelHeight(g.nav,e,animation);
        if(e.type().domain==Land&&!g.nav.deck.empty()&&g.nav.deck[g.nav.cell(e.p)])y=max(y,.51f);
        bool ability=e.abilityUntil>g.ticks;
        if(ability&&e.k==Mole)y-=.93f;
        if(ability&&e.k==Vanguard&&!reducedMotion){
            float age=4-(e.abilityUntil-g.ticks)*dt+partial;
            y+=2.83f*(1-bursts::ramp(age,0,.4f));
        }
        if(e.k==Valkyrie&&e.fetch){
            if(auto* cargo=g.get(e.fetch);cargo&&cargo->carrier==e.id)
                add(instance(modelSlot(cargo->k,cargo->experimental),e.p,y-1.08f,.57f/max(1.f,cargo->type().size),e.face,e.side));
        }
        if(transport(e.k)){
            bool ship=e.k==LandingShip;
            int slot=0;
            for(auto& u:g.all)if(u.carrier==e.id){
                V local{(slot%2-.5f)*1.14f,ship?-2.24f+1.28f*(slot/2):(slot/2-.5f)*1.63f};
                V p=e.p+unit(e.face)*local.x+perp(unit(e.face))*local.z;
                float scale=ship?.35f:.43f;
                if(u.type().size>1.3f)scale*=1.3f/u.type().size;
                add(instance(modelSlot(u.k,u.experimental),p,y+(ship?.77f:-.83f),scale,e.face,e.side));++slot;
            }
        }
        if(e.wet&&e.k==Jammer){
            add(instance(Pontoon,e.p,0,e.type().size*.59f,0,e.side,0,e.progress));y+=.28f;
        }
        float a=e.face;
        if(menu&&e.mobile()&&!e.side)a=homeScene?4.50f:2.38f;
        Kind model=e.model();
        if(e.k==Factory||e.k==Yard)a+=pi;
        float response=reducedMotion?.26f:1.f;
        float hullScale=e.experimental&&e.k!=Factory?1.6f:modelScale(model);
        auto unitMesh=instance(modelSlot(model,e.experimental),e.p,y,hullScale,a,e.side,response*e.hit/.13f,e.progress,e.moving&&!reducedMotion);
        if(!menu&&!e.mobile()&&e.up()&&e.hp<.72f*e.type().hp)
            unitMesh.moving=-1+e.hp/e.type().hp;
        // Beyond the moving flag, INFO.z 2 and 3 signal cloak and deployment.
        if(ability&&e.k==Phantom)unitMesh.moving=2;
        if((e.k==Fortress&&e.deployed)||(e.k==LandingShip&&!e.moving))unitMesh.moving=3;
        if(!e.side){
            unitMesh.value=float((flagship(e.k)?g.career.skin:0)+(e.cohesion?4:0));
            if(constants.livery[3]&&(e.k==HQ||g.career.signature(0,e.k)))unitMesh.value+=8;
        }
        bool visible=add(unitMesh);
        if(visible&&!menu&&detail&&e.up()){
            if(e.drones>0)escorts(add,g.nav,e,y,animation);
            if(!reducedMotion){
                bursts::specialist(particles,g,e,y,partial);
                if(quality&&!e.reboot&&e.hp<e.type().hp*.38f&&!e.inbound()&&e.k!=Sub){
                    bursts::Burst plume{particles,e.p,y,clamp(e.type().size,.62f,2.8f),g.time+partial,float(e.id%31)};
                    float damage=1-e.hp/(e.type().hp*.38f);
                    int layers=quality==2?5:3;
                    for(int j=0;j<layers;++j){
                        float age=fmodf(plume.t*.61f+plume.seed*.33f+float(j)/layers,1.f);
                        V drift={.54f*age*age,.12f*age*sinf(age*6+plume.seed)};
                        plume.puff(drift,.66f+1.45f*age,.18f+.44f*age,.26f*(1-age),
                                   (.32f+.43f*damage)*(1-age),j,1.18f);
                    }
                    if(damage>.33f)plume.add(bursts::Glow,{},.6f,.39f,.54f,bursts::gold,
                        damage*(.51f+.21f*sinf(plume.t*15+plume.seed)));
                }
                if(!e.orders.empty()&&e.orders.front().recover&&e.orders.front().workTicks>0){
                    bursts::Burst work{particles,e.p,y,1.45f,g.time+partial,float(e.id%31)};
                    work.weld(.5f);
                }
            }
        }
        if(visible&&detail&&e.up()&&!e.reboot&&constants.sunlight[0]>0&&
           (!e.mobile()||e.k==HQ)&&e.disabledUntil<=g.ticks){
            // Pairs of warm entrance lights only on visible, working facilities.
            // The additive halo sits on the apron, below the roof depth.
            bursts::Burst lamp{particles,e.p,y,1,0,0};
            float intensity=constants.sunlight[0];
            for(int hand:{-1,1}){
                V corner=V{hand*min(1.55f,e.type().size*.78f),e.type().size+.55f};
                lamp.add(bursts::Glow,corner,.36f,1.9f,1.9f*v.pitch,bursts::gold,.40f*intensity);
                lamp.add(bursts::Glow,corner,.59f,.26f,.21f,bursts::hot,.90f*intensity);
            }
        }
        if(visible&&!menu&&detail&&!reducedMotion&&e.progress<1){
            auto* builder=g.get(e.builder);
            if(builder&&builder->up()&&!builder->reboot&&(builder->fixed||
               (!builder->orders.empty()&&builder->orders.front().focus==e.id&&dist(builder->p,e.p)<6))){
                bursts::Burst weld{particles,e.p,y,e.type().size,g.time+partial,float(e.id%31)};
                weld.weld(e.progress);
            }
        }
        if(visible&&!menu&&!e.side&&v.scale()>=10.4f&&e.up()&&!e.inbound()&&veteran(e))
            bursts::insignia(particles,v,e,y,veteran(e));
        if(visible&&!menu&&detail&&!reducedMotion&&e.moving&&e.up()&&!e.inbound()&&
           !(ability&&(e.k==Mole||e.k==Phantom)))
            bursts::motion(particles,g.nav,v,e,y,t);
        if(visible&&detail&&e.up()&&!reducedMotion&&(model==Core||model==Power||(menu&&model==HQ))){
            // Small pools of light at the crystal, reactor cap and mech core.
            bursts::Burst glow{particles,e.p,y,1,t,0};
            float pulse=.21f+.04f*sinf(2.7f*t+e.id);
            if(model==HQ){
                V front=perp(unit(a+constants.pad[3]))*(-1.34f);
                glow.add(bursts::Glow,front,3.74f,1.15f,1.12f,bursts::ice,pulse*1.7f);
            }else{
                float height=model==Core?3.22f:3.69f;
                glow.add(bursts::Glow,{},height,2.04f,1.87f,bursts::ice,pulse);
            }
        }
        if(!menu&&detail&&!e.side&&e.k==Leviathan&&e.up()){
            // Count inbound reservations alongside occupants so touchdown
            // preserves the slot even when several aircraft arrive together.
            int slot=0;
            for(const auto& u:g.all){
                if(u.side!=e.side||u.hp<=0||!deckPlane(u.k))continue;
                if(u.carrier!=e.id&&(!u.inbound()||u.orders.front().focus!=e.id))continue;
                add(deckAircraft(u,e,slot,y,modelHeight(g.nav,u,animation)));
                if(++slot==deckCapacity)break;
            }
        }
        if(e.up()&&e.shield>0&&v.span<165&&(e.k!=Fortress||e.deployed)){
            auto field=instance(Dome,e.p,y,e.shieldReach(),0,e.side,response*e.absorbed/.44f);
            field.value=e.shield/e.shieldLimit();
            add(field);
        }
        // A power or technology interruption leaves the partially built model in place.
        if(e.k>=Factory&&e.k<=Field&&!e.queue.empty()&&e.built>=0){
            Kind job=e.queue.front();
            float scale=job==Leviathan?.16f:job==Behemoth?.44f:job==Tempest?.34f:job==Ship?.54f:.76f;
            if(job>=Vanguard)scale=min(scale,1.27f/spec[job].size);
            float done=e.built/e.queue.front().seconds();
            V spot=e.p;
            if(e.k==Field)spot+=perp(unit(e.face))*.94f;
            if(e.k==Factory)spot+=perp(unit(e.face))*(-.63f);
            bool prototypeJob=e.queue.front().experimental;
            if(prototypeJob)scale=job==Arty?.55f:.84f;
            auto assembly=instance(modelSlot(job,prototypeJob),spot,y+(e.k==Yard?.09f:.71f),scale,e.face,e.side,0,done);
            if(!e.side&&flagship(job))assembly.value=float(g.career.skin);
            if(add(assembly)&&!menu&&detail&&!reducedMotion&&g.producing(e)){
                bursts::Burst weld{particles,spot,assembly.y,1.26f,g.time+partial,float(e.id%31)};
                weld.weld(done);
            }
        }
    }
    for(auto [ghost,site]:preview){
        Kind model=g.nav.model(ghost,site);
        float y=g.nav.height(site);
        if(ghost==Jammer&&g.nav.coast(site)<0){
            add(instance(Pontoon,site,0,spec[ghost].size*.59f,0,!valid,.13f,.81f));y+=.28f;
        }
        add(instance(model,site,y,modelScale(model),ghost==Factory||ghost==Yard?pi:0,!valid,.13f,.81f));
    }
    size_t needed=0;
    for(auto& batch:batches)needed+=batch.size();
    reserveInstances(needed);
    D3D11_MAPPED_SUBRESOURCE mapped{};
    check(ctx->Map(instances.Get(),0,D3D11_MAP_WRITE_DISCARD,0,&mapped));
    std::array<UINT,meshSlots> offset{};
    UINT total=0;
    for(size_t k=0;k<batches.size();++k){
        const auto& a=batches[k];
        if(a.empty())continue;
        offset[k]=total;
        memcpy((Instance*)mapped.pData+total,a.data(),a.size()*sizeof(Instance));
        total+=UINT(a.size());
    }
    ctx->Unmap(instances.Get(),0);
    bindGeometry();
    auto drawBatch=[&](int k){
        if(!batches[k].empty())ctx->DrawInstanced(piece[k].count,UINT(batches[k].size()),piece[k].start,offset[k]);
    };
    auto drawSolids=[&](){
        for(int k=0;k<MeshCount;++k)drawBatch(k);
        for(int k=Experimental;k<meshSlots;++k)drawBatch(k);
    };
    D3D11_VIEWPORT vp{0,0,2048,2048,0,1};
    ctx->RSSetViewports(1,&vp);
    ctx->VSSetShader(light.Get(),nullptr,0);
    ctx->PSSetShader(nullptr,nullptr,0);
    ctx->ClearDepthStencilView(shadow.Get(),D3D11_CLEAR_DEPTH,1,0);
    ctx->OMSetRenderTargets(0,nullptr,shadow.Get());
    if(quality)drawSolids();
    float bg[]={.043f,.1f,.15f,1};
    vp.Width=float(width);vp.Height=float(heightPx);ctx->RSSetViewports(1,&vp);
    ctx->OMSetRenderTargets(1,rtv.GetAddressOf(),depth.Get());
    ctx->ClearRenderTargetView(rtv.Get(),bg);
    ctx->ClearDepthStencilView(depth.Get(),D3D11_CLEAR_DEPTH,1,0);
    ctx->VSSetShader(vs.Get(),nullptr,0);
    ctx->PSSetShader(ps.Get(),nullptr,0);
    ctx->PSSetShaderResources(0,1,shadowTex.GetAddressOf());
    ctx->PSSetSamplers(0,1,sample.GetAddressOf());
    // Ground triangles are laid out row by row. Skip rows outside even a
    // rotated view, allowing for the highest ridge and the camera offset.
    int first=clamp(int(floorf(v.center.z-extent))+12,0,g.nav.H+24);
    int last=clamp(int(ceilf(v.center.z+extent))+12,0,g.nav.H+24);
    UINT rowSize=6*(g.nav.W+24),start=piece[MeshCount].start;
    if(g.nav.frontier()){
        ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);
        int step=v.scale()<4.f?2:1;
        if(step==2)start+=stripRow(g.nav.W+24,1)*(g.nav.H+24);
        rowSize=stripRow(g.nav.W+24,step);
        first/=step;
        last=(last+step-1)/step;
    }
    if(first<last)ctx->DrawInstanced((last-first)*rowSize,1,start+first*rowSize,offset[MeshCount]);
    if(g.nav.frontier())ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    drawSolids();
    if(!batches[Dome].empty()){
        ctx->OMSetBlendState(translucent.Get(),nullptr,~0u);
        ctx->OMSetDepthStencilState(readDepth.Get(),0);
        drawBatch(Dome);
        ctx->OMSetDepthStencilState(nullptr,0);
        ctx->OMSetBlendState(nullptr,nullptr,~0u);
    }
    if(!overview&&(!menu||!particles.empty()))drawBursts(g,v,false,partial);
    ctx->OMSetRenderTargets(0,nullptr,nullptr);
    ID3D11ShaderResourceView* empty=nullptr;ctx->PSSetShaderResources(0,1,&empty);
    if(samples==1)ctx->CopyResource(frame.Get(),color.Get());
    else ctx->ResolveSubresource(frame.Get(),0,color.Get(),0,DXGI_FORMAT_B8G8R8A8_UNORM);
    if(overview){
        if(!overviewTerrain){
            D3D11_TEXTURE2D_DESC d{};frame->GetDesc(&d);d.BindFlags=d.MiscFlags=0;
            check(device->CreateTexture2D(&d,nullptr,&overviewTerrain));
        }
        ctx->CopyResource(overviewTerrain.Get(),frame.Get());terrainTime=t;
        drawBursts(g,v,true,partial);
    }
}
void Renderer::save(const char* name){
    D3D11_TEXTURE2D_DESC d{};frame->GetDesc(&d);
    d.Usage=D3D11_USAGE_STAGING;d.BindFlags=0;d.CPUAccessFlags=D3D11_CPU_ACCESS_READ;d.MiscFlags=0;
    ComPtr<ID3D11Texture2D> st;
    check(device->CreateTexture2D(&d,nullptr,&st));
    ctx->CopyResource(st.Get(),frame.Get());
    D3D11_MAPPED_SUBRESOURCE m{};check(ctx->Map(st.Get(),0,D3D11_MAP_READ,0,&m));
    BITMAPFILEHEADER file{};BITMAPINFOHEADER info{};
    file.bfType=0x4d42;file.bfOffBits=sizeof(file)+sizeof(info);file.bfSize=file.bfOffBits+width*heightPx*4;
    info.biSize=sizeof(info);info.biWidth=width;info.biHeight=-int(heightPx);info.biPlanes=1;info.biBitCount=32;
    std::ofstream out(name,std::ios::binary);
    out.write((char*)&file,sizeof(file));out.write((char*)&info,sizeof(info));
    for(UINT row=0;row<heightPx;++row)out.write((char*)m.pData+row*m.RowPitch,width*4);
    ctx->Unmap(st.Get(),0);
}
}
