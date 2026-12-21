// Offscreen stock skirmish. Draw client frames from both sides of a
// save boundary using the same local command and frame paths as rulesdata.
#include "rule_entities.h"
#include "../src/moho/DiskBootstrap.h"
#include "rulesdata_fixture.h"
#include "stock_simulation_native.h"
#include "stock_world_native.h"
#include "stock_file_native.h"
#include "terrain_frame_native.h"
#include "../src/moho/UnitScene.h"
#include "../src/moho/ReconBlip.h"
#include "../src/moho/UnitOverlay.h"

namespace savedview {
using namespace Moho;
using stockskirmish::Require;

struct HUD : draw::SceneGeometry {
    draw::UnitScene& units;
    draw::UnitOverlay& hud;
    UserFrameReceiver& receiver;
    UserOrderContext& orders;
    gpg::Vector3 focus;
    HUD(draw::UnitScene& u,draw::UnitOverlay& h,UserFrameReceiver& r,UserOrderContext& o,gpg::Vector3 f)
        :units(u),hud(h),receiver(r),orders(o),focus(f) {}
    bool ProjectDecals(const draw::Camera&,unsigned,draw::TerrainTargets&) override { return false; }
    void Depth(const draw::Camera& camera,gpg::gal::RenderTarget* fog,bool water,unsigned mask) override {
        units.Depth(camera,fog,water,mask);
    }
    void Opaque(const draw::Camera& camera,const draw::TerrainTargets& targets) override {
        units.Opaque(camera,targets);
    }
    void Blended(const draw::Camera& camera,const draw::TerrainTargets& targets) override {
        units.Blended(camera,targets);
        Require(hud.DrawSelection(camera,receiver,orders,1,.025f),"world selection");
        draw::LifeBarSettings bars;
        bars.forceEnemy=true;
        Require(hud.DrawBars(receiver,orders,{camera,focus,0,1,false,false},bars),"world health bars");
    }
};
struct Graphics {
    terrainframe::Display display;
    gpg::gal::DeviceD3D9& renderer{display.Open()};
    CD3DDeviceResources& resources;
    terrainframe::World world{"SC2_MP_001"};
    terrainframe::Library library;
    TerrainRenderData terrain;
    draw::TerrainView target;
    draw::UnitScene units{renderer,library,resources,*world.map};
    draw::UnitOverlay hud{library};
    const int initial;
    Graphics(CD3DDeviceResources& r,int tick):resources(r),initial(tick) {
        Require(terrain.Upload(*world.terrain,renderer,resources,library),"terrain upload");
        Require(target.Resize(renderer,terrainframe::width,terrainframe::height),"terrain targets");
        Require(units.LoadLighting("/maps/SC2_MP_001"),"unit lighting");
    }

    void Render(Sim& sim,UserFrameReceiver& receiver,UserOrderContext& orders,
                const gpg::Vector3& start) {
        // Sample both the save tick and its successor. Keep the camera
        // focused on the initial commander and approaching enemy units.
        auto tick=receiver.tick;
        if (tick!=4000 && tick!=4001 && tick!=4100 && tick!=4101 && tick!=4200 &&
            tick!=(initial==0 ? 4300 : initial==4000 ? 4330 : 4360)) return;
        auto center=start;
        center.x-=7.5f;
        center.z+=1.0f;
        CameraImpl camera(world.map->Width(),world.map->Height());
        ConfigureWorldCamera(camera,*world.map,{0,0},{float(terrainframe::width),float(terrainframe::height)},&center,34);
        Require(units.Update(receiver,ResourceManager::Get(),camera.View(),1),"unit update");
        for (int i=0;i<3000 && !units.Ready();++i) Sleep(2);
        Require(units.Ready(),"unit textures");
        // Static map models and ornaments have no simulation unit, bones
        // or health bar. Reconcile every drawn unit with its own actor.
        unsigned actors=0;
        for (const auto& item:receiver.Entries()) {
            auto id=item.first;
            auto* mesh=units.Find(id);
            if (!mesh || !receiver.FindUnit({id})) continue;
            ++actors;
            const auto& p=mesh->transform.position;
            const auto& q=mesh->transform.rotation;
            std::printf("visible %d %u %.9g %.9g %.9g %.9g %.9g %.9g %.9g %.9g %d %zu\n",
                        tick,id,p.x,p.y,p.z,q.w,q.x,q.y,q.z,mesh->health,mesh->lodIndex,mesh->palette.size());
            auto* ent=sim.mEntities->Find({id});
            auto* blip=ent ? ent->AsBlip():nullptr;
            auto* actor=blip ? blip->mSource.Get() : ent ? ent->AsUnit() : nullptr;
            // Visible enemy records refer to recon blips. Resolve their
            // unit IDs independently to check player and simulation positions.
            Require(actor!=nullptr,"missing source for visible model");
            const auto source=actor->GetPosition();
            Require(source.x==p.x && source.y==p.y && source.z==p.z,"drawn position differs from simulation");
            std::printf("source %d %u %u\n",tick,id,actor->mConstant.mEntity.value);
        }
        auto paint=[&](draw::SceneGeometry* layer,const char* name) {
            draw::TerrainFrame frame;
            frame.time=receiver.tick*.1f;
            frame.focusDistance=camera.EyeRange();
            Require(target.Draw(renderer,library,resources,terrain,*world.terrain,*world.environment,
                                camera.View(),frame,terrainframe::backdrop,{},layer),"render terrain with live material");
            return terrainframe::Readback(renderer,target.Color(),name);
        };
        auto terrainOnly=paint(nullptr,nullptr);
        const auto path="view-"+std::to_string(initial)+"-"+std::to_string(tick)+".png";
        Require(!std::filesystem::exists(path),"view already exists");
        // Render once without the HUD to measure its separate contribution.
        auto scene=paint(&units,nullptr);
        const auto c=units.Counts();
        HUD layer(units,hud,receiver,orders,camera.Focus());
        auto* commander=receiver.FindUnit({0});
        Require(commander!=nullptr,"missing player commander");
        orders.view.selected[0].Set(commander);
        auto overlay=paint(&layer,path.c_str());
        unsigned pixels=0;
        for (std::size_t i=0;i<scene.size();++i) pixels+=scene[i]!=overlay[i];
        std::printf("player view %d bars %u selection %u changed %u\n",
                    receiver.tick,hud.barCount,hud.bracketCount,pixels);
        Require(hud.barCount==actors && hud.bracketCount==1 && pixels>100,"missing player overlay");
        unsigned changed=0;
        for (std::size_t i=0;i<scene.size();++i) changed+=terrainOnly[i]!=scene[i];
        std::printf("live rendered %d units %u models %u groups %u depth %u opaque %u blended %u changed %u\n",
                    receiver.tick,actors,c.models,c.groups,c.depth,c.opaque,c.blended,changed);
        Require(units.Good() && actors && c.models>=actors && c.groups && c.depth && c.opaque && changed>250,
                "no visible unit on terrain");
    }
};

int Run(const char* gameData,const char* shaders,int checkpoint) {
    SCM_RegisterReflection();
    SCA_RegisterReflection();
    CScmResourceFactory meshes(&ResourceManager::Get());
    CScaResourceFactory animations(&ResourceManager::Get());
    CDiskWatchHost watch;
    D3DResourceCalls calls;
    calls.watch=&watch;
    calls.read=DISK_CopyFile;
    calls.resources=&ResourceManager::Get();
    CD3DDeviceResources devices(calls);
    devices.RegisterTextureFactories();
    bindtest::Entities host;
    DISK_SetFileSystem(DISK_CreateFileSystem({},"."));
    auto* fs=DISK_GetFileSystem();
    fs->AddSearchPath("data","/",true);
    for (auto name:{"bp.scd","lua.old","loc_US.scd","models.scd"}) fs->AddSearchPath(name,"/",false);
    for (auto name:{"maps.scd","textures.scd","z_diff1.scd","units.scd","props.scd",
                    "env.scd","z_dlc1.scd","z_dlc1_map_shared.scd"}) {
        auto path=std::string(gameData)+"/"+name;
        fs->AddSearchPath(path.c_str(),"/",false);
    }
    fs->AddSearchPath(shaders,"/",false);
    auto rules=RRuleGameRulesImpl::Create({},nullptr,{&watch});
    Require(rules!=nullptr,"rules failed to load");
    stockskirmish::Errors errors;
    SIM_RegisterArchive();
    SESSION_RegisterSavedGame();
    gpg::SER_RunHelpers();
    {
        Graphics render(devices,checkpoint);
        auto observe=[&](auto& sim,auto& view,auto& input,auto& start) {
            render.Render(sim,view,input,start);
        };
        auto before=stockworld::Instances();
        if (!checkpoint) stockfiles::Write(*rules,watch,true,observe);
        else stockfiles::Read(*rules,watch,checkpoint,true,observe);
        render.library.Verify();
        Require(before==stockworld::Instances(),"skirmish teardown");
    }
    Require(!errors.count && !errors.fatal,"stock saved-game callback errors");
    return 0;
}
} // namespace savedview

int main(int argc,char** argv) {
    try {
        if (argc!=4) return 3;
        for (int tick:{0,4000,4100})
            if (argv[3]==std::to_string(tick)) return savedview::Run(argv[1],argv[2],tick);
        return 3;
    } catch (const std::exception& e) {
        std::fprintf(stderr,"savedview failed (%s)\n",e.what());
        return 2;
    }
}
