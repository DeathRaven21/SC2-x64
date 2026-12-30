#pragma once
#include "stock_world_input.h"
#include "terrain_frame_native.h"
#include "../src/moho/UnitScene.h"
#include "../src/moho/ScenePostProcess.h"
#include "../src/moho/SceneRender.h"
#include "../src/moho/CommandMarkers.h"

namespace stockframe {
using namespace terrainframe;

struct View {
    stockworld::Session& session;
    gal::DeviceD3D9& renderer;
    CD3DDeviceResources& device;
    const std::string directory,base;
    draw::ScenePostProcess* post;
    World world;
    Library library;
    TerrainRenderData gpu;
    draw::TerrainView target;
    CameraImpl controller;
    bool cameraDefaultsLoaded=false;
    draw::UnitScene scene;
    draw::TerrainFrame frame;

    View(stockworld::Session& s,gal::DeviceD3D9& r,CD3DDeviceResources& d,
         const World::ReadInfo& info={},const std::string& id="SC2_MP_001",
         draw::ScenePostProcess* processing=nullptr)
        :session(s),renderer(r),device(d),directory("/maps/"+id),base(directory+"/"+id),post(processing),
         world(id,[&](const gpg::Bdf& file) {
             if (post) Require(post->ReadInfo(file),"Map post-processing settings");
             if (info) info(file);
         }),
         controller(world.map->Width(),world.map->Height()),
         scene(renderer,library,device,*world.map) {
        // A scenario can restrict the playable part of the full terrain.
        // The renderer has its own height field and camera runtime.
        Require(world.map->SetPlayableArea(s.sim.mMap->PlayableArea()),"Playable terrain");
        Require(gpu.Upload(*world.terrain,renderer,device,library),"Terrain upload");
        Require(target.Resize(renderer,width,height,post!=nullptr),"Targets");
        Require(scene.LoadLighting(directory),"Lighting");
        session.world.mCheckPath=true;
        session.input.camera=&controller;
        session.input.selection.visibleEntities=[this] {return session.receiver.Visible(session.camera);};
        session.input.selection.bounds=[this](const UserUnit& u,draw::Box3f& box) {
            return session.receiver.ModelBounds(u,box);
        };
        controller.tracking.bounds=session.input.selection.bounds;
        controller.tracking.pose=[this](const UserEntity& e,float fraction,int bone) {
            return session.receiver.Interpolate(e,fraction,bone);
        };
        controller.tracking.setCursor=[this](gpg::Vector3 p) {session.view.cursor=p;};
    }
    ~View() {
        if (post) post->Reset();
        session.input.camera=nullptr;
        session.input.selection.visibleEntities={};
        session.input.selection.bounds={};
    }
    void Focus(float x,float z,float zoom) {
        gpg::Vector3 center{x,session.sim.mMap->SurfaceHeight(x,z),z};
        // Bringing the camera home must preserve map and player settings.
        auto focus=cameraDefaultsLoaded?FocusWorldCamera:ConfigureWorldCamera;
        focus(controller,*session.sim.mMap,{0,0},{float(width),float(height)},&center,zoom);
        SyncCamera();
    }
    void SyncArea() {
        const auto& area=session.sim.mMap->PlayableArea();
        const auto& old=world.map->PlayableArea();
        if (old.x0==area.x0 && old.y0==area.y0 && old.x1==area.x1 && old.y1==area.y1) return;
        Require(world.map->SetPlayableArea(area),"Changed playable area");
        controller.playable=area;
        controller.ClampFocus();
    }
    void SyncCamera() { SyncCamera(controller); }
    void SyncCamera(const CameraImpl& camera) {
        session.camera=camera.View();
        session.cursorState.viewDistance=camera.EyeRange();
        frame.focusDistance=camera.EyeRange();
    }
    void Prepare(float fraction=1,bool wait=true,const draw::TerrainLights* lights=nullptr,
                 const draw::CommandMarkers* markers=nullptr,const CameraImpl* view=nullptr) {
        SyncCamera(view?*view:controller);
        frame.time=(session.receiver.tick+fraction-1.f)*.1f;
        auto& resources=ResourceManager::Get();
        if (markers)
            Require(scene.Update(session.receiver,resources,session.camera,fraction,{},lights,
                                 markers->Visible()),"Unit and marker update");
        else Require(scene.Update(session.receiver,resources,session.camera,fraction,{},lights),
                     "Unit scene update");
        if (wait) {
            for (int i=0;i<3000 && !scene.Ready();++i) Sleep(2);
            Require(scene.Ready(),"Deferred texture timeout");
        }
    }
    void Draw(draw::SceneGeometry* content,draw::TerrainTargets inputs={},draw::TerrainLights* lights=nullptr,
              const draw::RangeProjection& ranges={},bool presentToWindow=false) {
        const bool multisample=presentToWindow && renderer.GetContext().GetHead(0).sampleType!=0;
        // SkyState writes only RGB. Bloom samples the alpha left by the
        // scene clear. Keep the opaque test backdrop out of the player.
        const unsigned background=post ? draw::SceneRenderSettings::clearColor : backdrop;
        Require(target.Draw(renderer,library,device,gpu,*world.terrain,*world.environment,
                            session.camera,frame,background,inputs,content,lights,post && post->NeedsDepth(),ranges,
                            multisample?&renderer.GetHeadOutput(0):nullptr),
                "Scene composition");
        Require(scene.Good(),"Unit drawing");
        if (post) {
            Require(post->Composite(renderer,library,device,target,session.camera,frame.focusDistance,
                                    inputs.fogIntel!=nullptr),"World post-processing");
        }
    }
    Snapshot Capture(draw::SceneGeometry* content,const char* path=nullptr) {
        Draw(content);
        return Readback(renderer,target.Color(),path);
    }
};
} // namespace stockframe
