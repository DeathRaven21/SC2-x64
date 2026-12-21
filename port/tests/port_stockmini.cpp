#include "stock_frame_view.h"
#include "../src/moho/MiniMap.h"
#include "../src/moho/UnitOverlay.h"
#include "../src/moho/DoScript.h"
#include "../src/moho/GameColors.h"
#include "../src/moho/VisionPass.h"

namespace stockmini {
using namespace terrainframe;
using stockframe::View;
gal::DeviceD3D9* renderer=nullptr;
CD3DDeviceResources* device=nullptr;
const char* output=nullptr;

struct IconBindings {
    using Icons=decltype(REntityBlueprint::mStrategicIcons);
    std::map<REntityBlueprint*,Icons> original;
    draw::UnitOverlay& hud;
    explicit IconBindings(draw::UnitOverlay& h):hud(h) {
        ScriptState ui;
        GameColors colors;
        Require(DoScript(ui.Get(),"/lua/ui/game/strategicIcons.lua"),"Icon module");
        Require(!ui.Run("function import(path) assert(path=='/lua/ui/game/strategicIcons.lua'); "
                        "return _G end","@module"),"Icon import");
        auto& state=hud.LoadIcons(colors.Environment(),ui.Get());
        for (auto& image:state.icons.generic) Require(bool(image),"Generic icon");
        Require(state.colors.self && state.colors.unidentified,"Player colors");
    }
    void Prepare(const UserFrameReceiver& frame) {
        for (auto& [id,record]:frame.Entries()) {
            auto* bp=record.object->mBlueprint;
            if (!bp || bp->mStrategicIconName.mName.empty()) continue;
            if (original.try_emplace(bp,bp->mStrategicIcons).second)
                bp->REntityBlueprint::PostLoad(hud.ResourceHost(),hud.Textures());
        }
    }
    ~IconBindings() {
        for (auto& [bp,icons]:original) bp->mStrategicIcons=std::move(icons);
    }
};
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
    draw::ScenePostProcess post;
    View v(s,*renderer,*device,{},"SC2_MP_001",&post);
    v.Focus(position.x,position.z,80);
    v.Prepare();
    draw::TerrainTargets inputs;
    Require(pass.Project(*renderer,v.library,s.receiver,s.camera,1,v.frame,inputs),"Vision mask");
    Require(pass.Enabled() && inputs.fogIntel,"Player vision disabled");
    post.bloom=false;
    v.Draw(&v.scene,inputs);
    auto fogOnly=Readback(*renderer,v.target.Color(),nullptr);
    post.bloom=true;
    v.Draw(&v.scene,inputs);
    auto terrain=Readback(*renderer,v.target.Color(),nullptr);
    unsigned lit=0;
    for (unsigned i=0;i<terrain.size();++i) lit+=terrain[i]!=fogOnly[i];
    std::printf("Postprocess bloom %u pixels before inset\n",lit);
    Require(lit && lit<terrain.size()/10,"Expected local bloom before minimap");
    draw::UnitOverlay overlay(v.library);
    IconBindings icons(overlay);
    icons.Prepare(s.receiver);
    draw::MiniMap mini;
    Require(!mini.Ready() && mini.Load(*device,"/maps/SC2_MP_001/SC2_MP_001") && mini.Ready(),"Load minimap");
    constexpr gpg::Rect2f bounds{1081,51,1273,243};
    auto render=[&](const draw::VisionPass& vp,const char* file,const IResources* resources=nullptr) {
        gal::OutputContext context;
        gal::Viewport saved;
        renderer->GetOutput(context);
        renderer->GetViewport(saved);
        renderer->BeginScene();
        renderer->SetOutput({v.target.Color(),nullptr,~0u,~0u});
        renderer->SetViewport({0,0,width,height,0,1});
        bool good=mini.Draw(overlay,s.receiver,s.orders,*sim.mMap,s.camera,vp,bounds,
                            1,v.controller.Focus().y,resources,0);
        gal::Viewport after{};
        renderer->GetViewport(after);
        Require(after.width==width && after.height==height,"HUD viewport restore");
        renderer->EndScene();
        renderer->SetOutput(context);
        renderer->SetViewport(saved);
        auto image=Readback(*renderer,v.target.Color(),file);
        std::printf("Mini ok %d icons %u resources %u\n",int(good),mini.IconCount(),resources ? overlay.ResourceCount() : 0u);
        Require(good,"Mini composition");
        return image;
    };
    auto first=render(pass,output);
    unsigned inside=0,outside=0,yellow=0,blue=0,blueX=0,blueY=0;
    for (unsigned i=0;i<first.size();++i) {
        unsigned x=i%width,y=i/width;
        if (x<bounds.x0 || x>=bounds.x1 || y<bounds.y0 || y>=bounds.y1) {
            outside+=first[i]!=terrain[i];
            continue;
        }
        inside+=first[i]!=terrain[i];
        yellow+=first[i]==0xffff00;
        if ((first[i]&255)>175 && (first[i]>>8&255)<145 && (first[i]>>16)<60) {
            ++blue;
            blueX+=x;
            blueY+=y;
        }
    }
    std::printf("Map changed %u outside %u yellow %u blue %u\n",inside,outside,yellow,blue);
    Require(!outside && inside>36000 && yellow>=16 && blue && mini.IconCount()==3,"Map contents");
    auto q=draw::MiniMap::WorldAt(*sim.mMap,bounds,{float(blueX)/blue,float(blueY)/blue});
    std::printf("Blue icons at %.2f %.2f\n",q.x,q.y);
    Require(std::abs(q.x-position.x)<20 && std::abs(q.y-position.z)<20,"Minimap location");
    draw::VisionPass disabled;
    auto clear=render(disabled,nullptr);
    auto deposits=render(pass,nullptr,sim.mResources);
    unsigned dim=0,detected=0;
    for (unsigned i=0;i<first.size();++i) {
        dim+=first[i]!=clear[i];
        detected+=first[i]!=deposits[i];
    }
    std::printf("Mask changed %u deposits changed %u\n",dim,detected);
    Require(dim>33500 && detected && overlay.ResourceCount()==72,"Mask and deposit modes");
    Require(first==render(pass,nullptr),"Repeated inset");
    v.Focus(position.x-70,position.z+45,220);
    v.Prepare();
    auto moved=render(pass,nullptr);
    unsigned changed=0;
    for (unsigned i=0;i<first.size();++i) changed+=first[i]!=moved[i];
    std::printf("Camera changed %u\n",changed);
    Require(changed>=60 && changed<512,"Camera footprint");
    v.library.Verify();
}
} // namespace stockmini

int main(int argc,char** argv) {
    using namespace stockmini;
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
        std::fprintf(stderr,"Minimap check failed at %s\n",e.what());
        return 1;
    }
}
