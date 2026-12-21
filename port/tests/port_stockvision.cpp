#include "stock_frame_view.h"
#include "../src/moho/VisionPass.h"

namespace stockvision {
using namespace terrainframe;
using stockframe::View;
gal::DeviceD3D9* renderer=nullptr;
CD3DDeviceResources* device=nullptr;
const char* output=nullptr;

Snapshot Pixels(gal::RenderTarget* target,D3DFORMAT format) {
    auto* native=dynamic_cast<gal::RenderTargetD3D9*>(target);
    Require(native && native->Surface(),"Invalid target");
    D3DSURFACE_DESC desc{};
    Require(SUCCEEDED(native->Surface()->GetDesc(&desc)) && desc.Format==format,
            "Unexpected format "+std::to_string(desc.Format));
    auto* d=renderer->Native();
    IDirect3DSurface9* surface=nullptr;
    Require(SUCCEEDED(d->CreateOffscreenPlainSurface(desc.Width,desc.Height,format,
            D3DPOOL_SYSTEMMEM,&surface,nullptr)) && surface,"Offscreen surface");
    std::shared_ptr<IDirect3DSurface9> pixels(surface,[](auto* p){p->Release();});
    Require(SUCCEEDED(d->GetRenderTargetData(native->Surface(),surface)),"Copy surface");
    Snapshot result(desc.Width*desc.Height);
    D3DLOCKED_RECT rect{};
    Require(SUCCEEDED(surface->LockRect(&rect,nullptr,D3DLOCK_READONLY)),"Lock pixels");
    for (unsigned y=0;y<desc.Height;++y)
        std::memcpy(result.data()+y*desc.Width,static_cast<const char*>(rect.pBits)+y*rect.Pitch,
                    desc.Width*sizeof(unsigned));
    surface->UnlockRect();
    return result;
}

void ReadInfo(draw::VisionPass& pass) {
    BasicBDFLoadInterface io;
    gpg::Bdf file(io);
    auto key=Resolve("/maps/SC2_MP_001/SC2_MP_001.info.bdf");
    Require(DISK_LoadBdf(file,key.c_str())==gpg::Bdf::Ok && pass.ReadInfo(file),"Map visibility");
    float values[6];
    std::memcpy(values,file.Data(0)+0x1a8,sizeof(values));
    std::printf("Height fog %.2f %.2f %.2f intel %.2f %.2f %.2f\n",
                values[0],values[1],values[2],values[3],values[4],values[5]);
}

void Observe(Sim& sim,freshproduction::LocalClient& client) {
    VisionDB db(float(sim.mMap->Width()),float(sim.mMap->Height()));
    stockworld::Session s(sim,client);
    s.receiver.vision=&db;
    s.Prepare("");
    auto* commander=s.receiver.FindUnit({0});
    const auto position=commander->mPosition;
    gpg::fastvector_n<VisionDB::Circle,250> circles;
    db.Collect(circles,1);
    std::printf("Tick %d army %u fog %d circles %zu commander %.2f %.2f\n",
                s.receiver.tick,s.receiver.localArmy,int(s.receiver.fogOfWar),
                size_t(circles.size()),position.x,position.z);
    for (auto& c:circles) std::printf("Circle %.2f %.2f %.2f\n",c.center.x,c.center.y,c.radius);
    draw::VisionPass pass;
    ReadInfo(pass);
    View v(s,*renderer,*device);
    v.Focus(position.x,position.z,80);
    v.Prepare();
    draw::TerrainTargets inputs;
    auto draw=[&](float fraction=1) {
        Require(pass.Project(*renderer,v.library,s.receiver,s.camera,fraction,v.frame,inputs),"Vision mask");
        Require(v.target.Draw(*renderer,v.library,*device,v.gpu,*v.world.terrain,*v.world.environment,
                              s.camera,v.frame,backdrop,inputs,&v.scene),"Visible scene");
        Require(v.scene.Good(),"Unit draw");
    };
    draw();
    Require(pass.Enabled() && inputs.fogIntel,"Player vision disabled");
    const auto& spec=inputs.fogIntel->GetContext();
    auto mask=Pixels(inputs.fogIntel,D3DFMT_A8R8G8B8);
    unsigned light=0,edge=0,other=0;
    for (auto v:mask) {
        const auto a=v>>24;
        light+=a==255; edge+=a>0 && a<255; other+=(v&0xffffff)!=0;
    }
    unsigned sample=mask[unsigned(position.z*.5f)*spec.width+unsigned(position.x*.5f)]>>24;
    std::printf("Mask %ux%u lit %u edge %u other %u center %u\n",spec.width,spec.height,
                light,edge,other,sample);
    Require(spec.width*2==unsigned(sim.mMap->Width()) && spec.height*2==unsigned(sim.mMap->Height()) &&
            light && edge && !other && sample==255 && !mask.front(),"World mask channels");
    auto depth=Pixels(v.target.DepthMap().get(),D3DFMT_G16R16);
    auto before=Readback(*renderer,v.target.Color(),nullptr);
    Require(pass.Composite(*renderer,v.library,v.target),"Fog composition");
    auto after=Readback(*renderer,v.target.Color(),output);
    unsigned lit=0,dark=0,fade=0,errors=0,total=0,changed=0;
    for (unsigned i=0;i<depth.size();++i) {
        unsigned green=depth[i]>>16;
        lit+=green==65535;dark+=green==0;fade+=green!=0 && green!=65535;
        changed+=before[i]!=after[i];
        float factor=.67f+.33f*(green/65535.f);
        for (int k=0;k<24;k+=8) {
            int expected=int(float((before[i]>>k)&255)*factor+.5f);
            int diff=std::abs(expected-int((after[i]>>k)&255));
            total+=diff!=0;
            errors+=diff>1;
        }
    }
    std::printf("Depth lit %u dark %u edge %u changed %u rounded %u errors %u\n",
                lit,dark,fade,changed,total,errors);
    Require(!errors && lit>10000 && dark>10000 && fade>1000 && changed>10000,
            "ColorCorrect visibility mismatch");
    const auto army=s.receiver.localArmy;
    s.receiver.localArmy=~0u;
    draw();
    Require(!pass.Enabled() && !inputs.fogIntel,"Observer must see an unmasked map");
    s.receiver.localArmy=army;
    pass.fogOverride=true;
    s.receiver.fogOfWar=false;
    draw();
    Require(!pass.Enabled() && !inputs.fogIntel,"No fog in a visibility-disabled session");
    s.receiver.fogOfWar=true;
    pass.fogOverride=false;
    draw();
    Require(!inputs.fogIntel && v.target.DepthMap()->GetContext().format==9,"Depth-only fallback");
    Require(pass.Composite(*renderer,v.library,v.target),"Disabled fog");
    auto flat=Readback(*renderer,v.target.Color(),nullptr);
    auto unchanged=v.Capture(&v.scene);
    Require(flat==unchanged,"Depth-only regression");
    pass.fogOverride.reset();
    pass.Reset();
    draw();
    Require(pass.Enabled() && Pixels(inputs.fogIntel,D3DFMT_A8R8G8B8)==mask,
            "Recreated fog target changed");
    Require(pass.Composite(*renderer,v.library,v.target) &&
            Readback(*renderer,v.target.Color(),nullptr)==after,"Repeated fog frame");
    std::puts("Observer, disabled and repeat paths matched");

    // Drive the real command UI and publish player samples while the unit moves.
    auto dest=position+gpg::Vector3{5,0,-4};
    dest.y=sim.mMap->SurfaceHeight(dest.x,dest.z);
    s.Select(*commander);
    auto cursor=s.Aim(dest);
    Require(!cursor.target.Get(),"Commander destination");
    auto& e=s.event;
    e.keyCode=3; e.modifiers=32;
    s.input.Handle(e,cursor);
    e.type=MET_ButtonRelease; e.modifiers=0;
    s.input.Handle(e,cursor);
    Require(commander->mQueue->First(),"Predicted movement");
    unsigned changedMasks=0,interpolated=0;
    for (unsigned i=0;i<120;++i) {
        client.Advance();
        if (i%5) continue;
        v.Prepare(.5f);
        draw(.5f);
        auto halfway=Pixels(inputs.fogIntel,D3DFMT_A8R8G8B8);
        changedMasks+=halfway!=mask;
        Require(pass.Composite(*renderer,v.library,v.target),"Moving fog");
        Require(pass.Project(*renderer,v.library,s.receiver,s.camera,1,v.frame,inputs),"Next mask");
        auto current=Pixels(inputs.fogIntel,D3DFMT_A8R8G8B8);
        interpolated+=current!=halfway;
    }
    std::printf("Move tick %d changed %u interpolated %u\n",s.receiver.tick,changedMasks,interpolated);
    Require(changedMasks && interpolated && !commander->mQueue->First(),"Moving vision");
    v.library.Verify();
}
} // namespace stockvision

int main(int argc,char** argv) {
    using namespace stockvision;
    if (argc!=4) return 2;
    std::setvbuf(stdout,nullptr,_IONBF,0);
    try {
        Display display;
        renderer=&display.Open();
        UserUnit::RegisterReflection();
        CDiskWatchHost watch;
        D3DResourceCalls calls;
        calls.watch=&watch;
        calls.resources=&ResourceManager::Get();
        calls.read=DISK_CopyFile;
        CD3DDeviceResources resources(calls);
        device=&resources;
        output=argv[3];
        return stockskirmish::Run(false,Observe,argv[1],argv[2],device);
    } catch (const std::exception& e) {
        std::fprintf(stderr,"Player visibility check failed at %s\n",e.what());
        return 1;
    }
}
