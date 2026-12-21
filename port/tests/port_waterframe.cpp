#include "stock_frame_view.h"
#include "stock_build_input.h"
#include "../src/moho/SceneShadows.h"
#include "../src/moho/SceneWater.h"

namespace stockframe {
gal::DeviceD3D9* renderer=nullptr;
CD3DDeviceResources* device=nullptr;
const char* output=nullptr;

unsigned Changed(const Snapshot& a,const Snapshot& b) {
    Require(a.size()==b.size(),"Frame dimensions");
    unsigned count=0;
    for (std::size_t i=0;i<a.size();++i) count+=a[i]!=b[i];
    return count;
}

struct Scene final : draw::SceneGeometry {
    draw::UnitScene* models;
    draw::SkyDome& sky;
    Library& library;
    Scene(draw::SkyDome& background,Library& shaders,draw::UnitScene* scene)
        : models(scene),sky(background),library(shaders) {}
    bool ProjectDecals(const draw::Camera&,unsigned,draw::TerrainTargets&) override { return false; }
    void Depth(const draw::Camera& c,gal::RenderTarget* fog,bool wet,unsigned mask) override {
        if (models) models->Depth(c,fog,wet,mask);
    }
    void Opaque(const draw::Camera& c,const draw::TerrainTargets& inputs) override {
        Require(sky.Draw(*renderer,library,*device,c),"Draw sky");
        if (models) models->Opaque(c,inputs);
    }
    void Blended(const draw::Camera& c,const draw::TerrainTargets& inputs) override {
        if (models) models->Blended(c,inputs);
    }
};

void CheckMap(stockworld::Session& s,const std::string& name,bool live,int quality) {
    draw::SkyDome sky;
    World world(name,[&](const gpg::Bdf& file) { Require(sky.ReadInfo(file),"Sky map"); });
    auto& map=*world.map;
    auto& mesh=*world.terrain;
    auto& env=*world.environment;
    sky.SetBounds(map);
    const std::string dir="/maps/"+name;
    Library library;
    TerrainRenderData gpu;
    Require(gpu.Upload(mesh,*renderer,*device,library),"Terrain upload");
    draw::TerrainView target;
    Require(target.Resize(*renderer,width,height),"Render targets");
    draw::SceneWater water(*renderer,library,*device,map);
    draw::UnitScene units(*renderer,library,*device,map);
    draw::SceneShadows shadows(*renderer,library,*device,map);
    UserOrderContext emptyOrders{s.driver,s.db,s.view};
    emptyOrders.rules=s.orders.rules;
    UserFrameReceiver empty(emptyOrders,map.Width(),map.Height());
    auto& receiver=live?s.receiver:empty;
    auto& host=ResourceManager::Get();
    CameraImpl view(map.Width(),map.Height());
    float h=map.Bounds().high.y+8;
    float x=map.Width()*.5f,z=map.Height()*.5f;
    ConfigureWorldCamera(view,map,{0,0},{float(width),float(height)});
    auto& lens=view.View();
    lens.SetViewport({0,0},{float(width),float(height)});
    lens.SetFPS(float(width)/height);
    if (live) lens.SetLookAt({530,h,550},{530,h-15,450},{0,1,0});
    else if (name=="SC2_MP_106") lens.SetLookAt({680,95,940},{665,74,1060},{0,1,0});
    else if (name=="SC2_CA_U05") lens.SetLookAt({960,73,610},{970,21,410},{0,1,0});
    else lens.SetLookAt({x,h+z*.3f,z*1.5f},{x,map.HasWater()?map.WaterElevation():h-8,z},{0,1,0});
    Scene scene(sky,library,live?&units:nullptr);
    draw::TerrainFrame frame;
    frame.width=width;
    frame.height=height;
    frame.focusDistance=100;
    frame.time=s.receiver.tick*.1f;
    if (live) {
        Require(units.LoadLighting(dir) && units.Update(receiver,host,lens,1),"Scene models");
        Require(shadows.Initialize(dir,2) && shadows.Prepare(receiver,host,view,1,env),"Shadows");
        for (int i=0;i<3000 && (!units.Ready() || !shadows.Ready());++i) Sleep(2);
        Require(units.Ready() && shadows.Ready(),"Texture timeout");
    }
    auto prepare=[&](UserFrameReceiver& player) {
        Require(water.Prepare(player,host,lens,1,env,mesh),"Prepare reflection");
        for (int i=0;i<3000 && !water.Ready();++i) Sleep(2);
        Require(water.Ready(),"Water texture timeout");
    };
    auto render=[&](bool use,const char* path=nullptr) {
        draw::TerrainTargets t{};
        if (live) Require(shadows.Draw(t),"Shadow draw");
        Require(water.Draw(gpu,mesh,env,lens,frame,sky,t,live?&shadows.Layout():nullptr),
                "Reflection draw");
        Require(bool(t.reflection)==water.Reflecting(),"Water target publication");
        if (t.reflection) {
            auto& desc=t.reflection->GetContext();
            Require(desc.width==width/2 && desc.height==height/2 && desc.format==2,"Reflection dimensions");
        }
        if (!use) t.reflection=nullptr;
        Require(target.Draw(*renderer,library,*device,gpu,mesh,env,lens,frame,backdrop,t,&scene),
                "Water composition");
        return Readback(*renderer,target.Color(),path);
    };
    Require(water.Initialize(dir,1),"Environment setting");
    prepare(receiver);
    Require(!water.Reflecting(),"Quality one");
    auto before=render(true);
    Require(water.Initialize(dir,quality),"Reflection setting");
    prepare(receiver);
    auto without=render(false);
    auto reflected=render(true,live?output:nullptr);
    auto stats=water.Counts();
    auto active=water.Reflecting();
    auto repeat=render(true);
    prepare(empty);
    auto noUnits=render(true);
    prepare(receiver);
    auto restored=render(true);
    Require(water.Initialize(dir,1),"Restore environment setting");
    prepare(receiver);
    auto after=render(true);
    unsigned changed=Changed(reflected,without);
    unsigned delta=Changed(reflected,before);
    unsigned drift=Changed(reflected,repeat)+Changed(reflected,restored);
    unsigned off=Changed(after,before);
    std::printf("Water %s quality %d flags %d%d%d active %d models %u draws %u changed %u delta %u units %u repeat %u off %u\n",
                name.c_str(),quality,env.Flag(0),env.Flag(1),env.Flag(2),active,stats.models,
                stats.opaque+stats.blended,changed,delta,Changed(reflected,noUnits),drift,off);
    library.Verify();
    if (live) Require(stats.opaque && Changed(reflected,noUnits),"Reflected model contribution");
    Require(!drift && !off,"Reflection replay");
    if (map.HasWater()) Require(active && changed && delta,"Visible reflections");
    else Require(!active && !changed && !delta,"Dry map");
}

void Render(stockworld::Session& s) {
    CheckMap(s,"SC2_MP_001",true,3);
    CheckMap(s,"SC2_MP_106",false,2);
    CheckMap(s,"SC2_CA_U05",false,3);
    CheckMap(s,"SC2_MP_306",false,3);
}

void Observe(Sim& sim,freshproduction::LocalClient& client) {
    stockbuild::WithSession(sim,client,Render);
}
} // namespace stockframe

int main(int argc,char** argv) {
    using namespace stockframe;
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
        std::fprintf(stderr,"Water frame check failed at %s\n",e.what());
        return 1;
    }
}
