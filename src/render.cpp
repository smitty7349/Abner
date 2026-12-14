#include "app.h"
#include <d3dcompiler.h>
#include <fstream>

namespace riven {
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
    for(auto mode:{D3D_DRIVER_TYPE_HARDWARE,D3D_DRIVER_TYPE_WARP}){
        auto res=D3D11CreateDeviceAndSwapChain(nullptr,mode,nullptr,D3D11_CREATE_DEVICE_BGRA_SUPPORT,
            nullptr,0,D3D11_SDK_VERSION,&desc,&swap,&device,nullptr,&ctx);
        if(SUCCEEDED(res)){software=mode==D3D_DRIVER_TYPE_WARP;break;}
        if(mode==D3D_DRIVER_TYPE_WARP)check(res);
    }
    UINT levels=0;
    device->CheckMultisampleQualityLevels(desc.BufferDesc.Format,4,&levels);
    if(!levels||software)samples=1;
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
    D3D11_DEPTH_STENCIL_DESC glass{};
    glass.DepthEnable=TRUE;glass.DepthWriteMask=D3D11_DEPTH_WRITE_MASK_ZERO;
    glass.DepthFunc=D3D11_COMPARISON_LESS_EQUAL;
    check(device->CreateDepthStencilState(&glass,&readDepth));
    D3D11_BUFFER_DESC b{};b.ByteWidth=64;b.BindFlags=D3D11_BIND_CONSTANT_BUFFER;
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
static void outpostRuins(vector<Instance>& scene,const Game& g){
    // Neutral debris has no simulation entity. The scene marks derelict
    // meshes with side -2 so the shader can buckle and darken them.
    auto wreck=[&](Kind k,V p,float scale,float angle,float damage){
        auto o=instance(k,p,g.nav.height(p)-.18f,scale,angle,-2);
        o.value=damage;
        scene.push_back(o);
    };
    float yaw=.34f;
    for(auto& b:g.beacons){
        if(g.nav.coast(b.p)<=0)continue;
        // Keep the relay and the approach through the middle unobstructed.
        V axis=unit(yaw),across=perp(axis);
        wreck(Factory,b.p+axis*10.7f,.87f,yaw+1.4f,.82f);
        wreck(Radar,b.p+axis*9+across*5,.86f,yaw,.64f);
        wreck(Power,b.p-axis*9.7f,.94f,yaw+2.7f,.74f);
        wreck(Depot,b.p-axis*9+across*4,.76f,yaw,.42f);
        for(int j=0;j<17;++j){
            float a=yaw+j*2.8f;
            V p=b.p+unit(a)*(7.4f+.91f*(j%6));
            wreck(Rock,p,.55f+.13f*(j%5),a,.34f);
        }
        yaw+=1.19f;
    }
}
void Renderer::bake(Game& g){
    terrainTime=-1;
    // Rebuild immutable geometry only when the selected map changes.
    scenery.clear();
    const auto& area=g.nav;
    Asset bin(101);
    auto ptr=bin.data+4,end=bin.data+bin.size;
    if(memcmp(bin.data,"ABN1",4))throw std::runtime_error("Invalid mesh file");
    const int w=area.W+24,h=area.H+24;
    size_t landCount=area.frontier()?stripRow(w,1)*h+stripRow(w,2)*(h/2):w*h*6;
    vector<Vertex> data;
    data.reserve(bin.size/sizeof(Vertex)+landCount+56*16*6);
    for(int k=0;k<MeshCount;++k){
        if(ptr+4>end)throw std::runtime_error("Missing mesh");
        UINT n;memcpy(&n,ptr,4);ptr+=4;
        if(n==0||n%3||n>(end-ptr)/sizeof(Vertex))throw std::runtime_error("Broken mesh");
        piece[k]={UINT(data.size()),n};
        auto start=data.size();data.resize(start+n);
        memcpy(data.data()+start,ptr,n*sizeof(Vertex));ptr+=n*sizeof(Vertex);
    }
    std::mt19937 gen(147);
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
    for(const auto& prop:g.scenery){
        auto o=instance(prop.k,prop.p,area.height(prop.p)-.075f,prop.size,prop.yaw);
        if(area.frontier())o.value=prop.k==Rock?1.f:-1.f;
        scenery.push_back(o);
    }
    if(area.frontier())outpostRuins(scenery,g);
}
void Renderer::resize(UINT w,UINT h,View& v){
    if(!w||!h||(width==w&&heightPx==h))return;
    overviewTerrain.Reset();terrainTime=-1;
    ctx->ClearState();ui.Reset();ink.Reset();map.Reset();frame.Reset();color.Reset();rtv.Reset();depth.Reset();
    width=w;heightPx=h;
    check(swap->ResizeBuffers(0,w,h,DXGI_FORMAT_UNKNOWN,0));
    check(swap->GetBuffer(0,IID_PPV_ARGS(&frame)));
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
void Renderer::bakeMap(const Landscape& area){
    auto fmt=D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM,D2D1_ALPHA_MODE_IGNORE);
    vector<unsigned> pixels(area.N);
    for(int i=0;i<area.N;++i){
        V p=area.pos(i);
        float c=area.coast(p);
        if(area.frontier()){
            // Index by Surface, in the same order as the navigation rules.
            static constexpr unsigned rust[]={0xffad6843,0xffecc18b,0xff713c31,0xff627659,0xff4bbbb6,0xff12546c,0xffeae2d1,0xff1c5746};
            static constexpr unsigned delta[]={0xff498857,0xffd5b580,0xff8c9573,0xff1c5746,0xff26a89a,0xff104966,0xffeae2d1,0xff1c5746};
            int tile=int(area.surface(p,c));
            pixels[i]=area.id==MapId::Badlands?rust[tile]:delta[tile];
            if(c>=0&&c<1.5f)pixels[i]=0xffded3aa;
            continue;
        }
        bool snow=area.id==MapId::Divide;
        switch(area.surface(p,c)){
        case Surface::Water:pixels[i]=0xff113b54;break;
        case Surface::Shoal:pixels[i]=0xff20758b;break;
        case Surface::Road:pixels[i]=0xffb39368;break;
        case Surface::Ridge:pixels[i]=snow?0xffc4d3db:0xff87928a;break;
        case Surface::Marsh:pixels[i]=0xff2a5750;break;
        default:pixels[i]=c<1.5?0xffb3aa83:snow?0xff718b93:0xff50735d;
        }
    }
    check(ui->CreateBitmap(D2D1::SizeU(area.W,area.H),pixels.data(),area.W*4,
        D2D1::BitmapProperties(fmt),map.ReleaseAndGetAddressOf()));
}

void Renderer::draw(Game& g,const View& v,float t,bool menu,int ghost,V site,bool valid){
    // Only the fixed, north-up overview reuses terrain. Occupants, scores,
    // ore, contact quality, orders and effects are all live HUD layers.
    bool overview=!menu&&ghost<0&&v.overview();
    if(overview&&overviewTerrain&&terrainTime>=0&&t>=terrainTime&&t-terrainTime<.6f){
        ctx->CopyResource(frame.Get(),overviewTerrain.Get());
        return;
    }
    for(auto& a:batches)a.clear();
    auto add=[&](Instance obj){
        V pixel=v.screen({obj.x,obj.z},obj.y);
        float margin=(obj.kind==Leviathan?21.f:obj.kind==Dome?obj.scale+4.f:8.f)*v.scale();
        if(pixel.x>-margin&&pixel.x<v.w+margin&&pixel.z>-margin&&pixel.z<v.h+margin)
            batches[int(obj.kind)].push_back(obj);
    };
    for(const auto& o:scenery){
        if(g.nav.frontier()&&o.side>=-1&&o.scale*v.scale()<1.65f)continue;
        if(!g.cover[g.nav.cell({o.x,o.z})].cleared)add(o);
    }
    batches[MeshCount].push_back(instance(MeshCount,{},0));
    if(!overview)for(auto& b:g.beacons)add(instance(Relay,b.p,g.nav.height(b.p),1,0,b.owner));
    if(!overview)for(V p:g.seams){
        bool free=true;
        for(auto& e:g.all)if(e.k==Mine&&sq(e.p-p)<1)free=false;
        if(free)add(instance(Ore,p,g.nav.height(p)));
    }
    if(!overview)for(auto& e:g.all)if(e.active()&&(e.side==0||e.sight==2)){
        if(!menu&&v.scale()<7.8f&&trainedUnit(e.k)&&e.k!=Leviathan)continue;
        float y=g.nav.height(e.p)+airY(e.k);
        if(e.k==Ferry){
            int slot=0;
            for(auto& u:g.all)if(u.carrier==e.id){
                V local{(slot%2-.5f)*1.14f,(slot/2-.5f)*1.63f};
                V p=e.p+unit(e.face)*local.x+perp(unit(e.face))*local.z;
                add(instance(u.k,p,y-.83f,.43f,e.face,e.side));++slot;
            }
        }
        if(e.plane()||e.k==Raider||e.k==Engineer||e.k==ShieldPack)y+=.17f+.094f*sinf(t*2.6f+e.id);
        if(e.type().domain==Sea)y+=.061f*sinf(t*1.88f+e.id);
        if(e.wet&&e.k==Jammer){
            add(instance(Pontoon,e.p,0,e.type().size*.59f,0,e.side,0,e.progress));y+=.28f;
        }
        float a=e.face;
        if(menu&&e.mobile()&&!e.side)a=2.38f;
        Kind model=e.model();
        if(e.k==Factory||e.k==Yard)a+=pi;
        add(instance(model,e.p,y,modelScale(model),a,e.side,e.hit/.13f,e.progress,e.moving));
        if(e.up()&&e.shield>0&&v.span<165){
            auto field=instance(Dome,e.p,y,shieldRadius(e.k),0,e.side,e.absorbed/.44f);
            field.value=e.shield/shieldMax(e.k);
            add(field);
        }
        // A power or technology interruption leaves the partially built model in place.
        if(e.k>=Factory&&e.k<=Field&&!e.queue.empty()&&e.built>=0){
            Kind job=e.queue.front();
            float scale=job==Leviathan?.16f:job==Ship?.54f:.76f;
            float done=e.built/spec[job].seconds;
            V spot=e.p;
            if(e.k==Field)spot+=perp(unit(e.face))*.94f;
            if(e.k==Factory)spot+=perp(unit(e.face))*(-.63f);
            add(instance(job,spot,y+(e.k==Yard?.09f:.71f),scale,e.face,e.side,0,done));
        }
    }
    if(ghost>=0){
        Kind model=g.nav.model(Kind(ghost),site);
        float y=g.nav.height(site);
        if(ghost==Jammer&&g.nav.coast(site)<0){
            add(instance(Pontoon,site,0,spec[ghost].size*.59f,0,!valid,.13f,.81f));y+=.28f;
        }
        add(instance(model,site,y,modelScale(model),ghost==Factory||ghost==Yard?pi:0,!valid,.13f,.81f));
    }
    float constants[]={v.center.x,v.center.z,v.span,v.h/v.scale(),v.pitch,v.up,t,float(menu),v.right.x,v.right.z,v.offset(),0,
        float(g.nav.W),float(g.nav.H),float(g.nav.id),g.nav.scale};
    ctx->UpdateSubresource(params.Get(),0,nullptr,constants,0,0);
    size_t needed=0;
    for(auto& batch:batches)needed+=batch.size();
    if(needed>instanceCapacity){
        instanceCapacity=needed+needed/2;
        D3D11_BUFFER_DESC desc{};
        desc.ByteWidth=UINT(sizeof(Instance)*instanceCapacity);
        desc.Usage=D3D11_USAGE_DYNAMIC;desc.BindFlags=D3D11_BIND_VERTEX_BUFFER;
        desc.CPUAccessFlags=D3D11_CPU_ACCESS_WRITE;
        check(device->CreateBuffer(&desc,nullptr,instances.ReleaseAndGetAddressOf()));
    }
    D3D11_MAPPED_SUBRESOURCE mapped{};
    check(ctx->Map(instances.Get(),0,D3D11_MAP_WRITE_DISCARD,0,&mapped));
    size_t total=0;
    for(auto& a:batches)if(!a.empty()){
        memcpy((Instance*)mapped.pData+total,a.data(),a.size()*sizeof(Instance));total+=a.size();
    }
    ctx->Unmap(instances.Get(),0);
    ctx->IASetInputLayout(input.Get());
    ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    UINT strides[]={sizeof(Vertex),sizeof(Instance)},offsets[]={0,0};
    ID3D11Buffer* buffers[]={vertices.Get(),instances.Get()};
    ctx->IASetVertexBuffers(0,2,buffers,strides,offsets);
    ctx->VSSetConstantBuffers(0,1,params.GetAddressOf());
    ctx->PSSetConstantBuffers(0,1,params.GetAddressOf());
    ctx->RSSetState(raster.Get());
    auto drawBatch=[&](int k,UINT at){
        if(!batches[k].empty())ctx->DrawInstanced(piece[k].count,UINT(batches[k].size()),piece[k].start,at);
    };
    D3D11_VIEWPORT vp{0,0,2048,2048,0,1};
    ctx->RSSetViewports(1,&vp);
    ctx->VSSetShader(light.Get(),nullptr,0);
    ctx->PSSetShader(nullptr,nullptr,0);
    ctx->ClearDepthStencilView(shadow.Get(),D3D11_CLEAR_DEPTH,1,0);
    ctx->OMSetRenderTargets(0,nullptr,shadow.Get());
    UINT at=0;
    for(int k=0;k<MeshCount;++k){drawBatch(k,at);at+=UINT(batches[k].size());}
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
    float extent=v.span*.5f*fabsf(v.right.z)+
        (v.h*.5f/v.scale()+fabsf(v.offset())+5*v.up)*fabsf(v.right.x)/v.pitch;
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
    if(first<last)ctx->DrawInstanced((last-first)*rowSize,1,start+first*rowSize,at);
    if(g.nav.frontier())ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    at=0;
    for(int k=0;k<MeshCount;++k){drawBatch(k,at);at+=UINT(batches[k].size());}
    if(!batches[Dome].empty()){
        ctx->OMSetBlendState(translucent.Get(),nullptr,~0u);
        ctx->OMSetDepthStencilState(readDepth.Get(),0);
        drawBatch(Dome,at+UINT(batches[MeshCount].size()));
        ctx->OMSetDepthStencilState(nullptr,0);
        ctx->OMSetBlendState(nullptr,nullptr,~0u);
    }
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
