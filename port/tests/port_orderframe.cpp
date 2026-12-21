#include "stock_frame_view.h"
#include "../src/moho/UnitOverlay.h"
#include "../src/moho/PrimBatcher.h"
#include "../src/moho/BatchTexture.h"
#include "../src/moho/CommandLine.h"
#include "../src/moho/VisionPass.h"

namespace orderframe {
using namespace stockframe;
gal::DeviceD3D9* renderer=nullptr;
CD3DDeviceResources* device=nullptr;
const char* output=nullptr;

unsigned Changed(const Snapshot& a,const Snapshot& b) {
    Require(a.size()==b.size(),"Frame size");
    unsigned n=0;
    for (std::size_t i=0;i<a.size();++i) n+=a[i]!=b[i];
    return n;
}

struct Geometry final : draw::SceneGeometry {
    View& view;
    CommandFeedback& feedback;
    draw::UnitOverlay hud;
    bool brackets=false;
    Geometry(View& v,CommandFeedback& f) : view(v),feedback(f),hud(v.library) {}
    bool ProjectDecals(const draw::Camera&,unsigned,draw::TerrainTargets&) override { return false; }
    void Depth(const draw::Camera& c,gal::RenderTarget* fog,bool wet,unsigned mask) override {
        view.scene.Depth(c,fog,wet,mask);
    }
    void Opaque(const draw::Camera& c,const draw::TerrainTargets& t) override {
        view.scene.Opaque(c,t);
    }
    void Blended(const draw::Camera& c,const draw::TerrainTargets& t) override {
        auto& s=view.session;
        if (brackets) Require(hud.DrawSelection(c,s.receiver,s.orders,1,0),"Ground selection");
        feedback.Draw(hud.Primitives(),c.matrices.view,c.matrices.projection);
        view.scene.Blended(c,t);
    }
};

void Observe(Sim& sim,freshproduction::LocalClient& client) {
    VisionDB vision(float(sim.mMap->Width()),float(sim.mMap->Height()));
    stockworld::Session s(sim,client);
    s.receiver.vision=&vision;
    CommandFeedback feedback(ResourceManager::Get());
    CommandFeedbackLuaBindings binding(s.groups,feedback);
    feedback.rules=sim.mRules;
    s.Prepare("",[&](const SimFrame& f) { feedback.tick=f.mTick; });
    draw::ScenePostProcess post;
    draw::VisionPass fog;
    draw::CommandMarkers models;
    View v(s,*renderer,*device,[&](const gpg::Bdf& file) {
        Require(fog.ReadInfo(file),"Visibility settings");
    },"SC2_MP_001",&post);
    Geometry geometry(v,feedback);
    feedback.textures=&geometry.hud.Textures();
    auto& commander=*s.receiver.FindUnit({0});
    auto at=commander.mPosition;
    v.Focus(at.x,at.z,65);
    s.Select(commander);
    auto render=[&](unsigned tick,float fraction,const char* file=nullptr) {
        models.Prepare(feedback,ResourceManager::Get(),s.camera,tick,fraction);
        v.Prepare(1,true,nullptr,&models);
        draw::TerrainTargets inputs;
        Require(fog.Project(*renderer,v.library,s.receiver,s.camera,1,v.frame,inputs) && fog.Enabled(),
                "Player vision");
        v.Draw(&geometry,inputs);
        return Readback(*renderer,v.target.Color(),file);
    };
    auto dest=at+gpg::Vector3{5,0,-4};
    dest.y=sim.mMap->SurfaceHeight(dest.x,dest.z);
    auto cursor=s.Aim(dest);
    Require(!cursor.target.Get(),"Move target");
    const auto now=feedback.tick;
    auto plain=render(now,1);
    geometry.brackets=true;
    auto selected=render(now,1);
    auto brackets=Changed(plain,selected);
    std::printf("Order selection %u pixels tick %u\n",brackets,now);
    Require(brackets && feedback.Markers().empty(),"Selected commander");
    // Shift-right-click takes the queued command path in commandmode.lua.
    // Issuing an immediate command in idle mode reaches EndCommandMode,
    // which indexes modeData while it is false in the supplied script.
    stockworld::Script(s.L,"shift=true");
    auto& e=s.event;
    e.keyCode=3; e.modifiers=33;
    s.input.Handle(e,cursor);
    e.type=MET_ButtonRelease; e.modifiers=1;
    s.input.Handle(e,cursor);
    Require(commander.mQueue->First(),"Predicted move");
    stockworld::Script(s.L,"assert(issued and issued.CommandType=='FormMove' and not issued.Clear)");
    Require(feedback.Markers().size()==1,"Predicted move marker");
    auto& blip=feedback.Markers().front();
    Require(blip.visual && blip.animated && blip.pose && blip.createdAt==now &&
            blip.pose->mUserAnims.size()==1 && blip.duration==.7f,"Stock animated marker");
    std::printf("Marker %s scale %.3f bones %zu\n",blip.mesh->mName.c_str(),blip.scale,
                blip.pose->mBones.size());
    auto moved=render(now+2,.5f,output);
    Require(models.Visible().size()==1 && !models.Visible().front().mesh->palette.empty(),"Visible move marker");
    auto later=render(now+4,.5f);
    auto again=render(now+2,.5f);
    feedback.Advance(.7f);
    Require(feedback.Markers().size()==1,"Exact duration boundary");
    feedback.Advance(.001f);
    auto gone=render(now,1);
    std::printf("Marker move %u animated %u repeat %u expired %u\n",Changed(selected,moved),
                Changed(moved,later),Changed(moved,again),Changed(gone,selected));
    Require(moved!=selected && later!=moved && moved==again && gone==selected &&
            models.Visible().empty(),"Animation and expiry");
    const char* args[]{"local","/reverserightclickmode"};
    CommandLine options(2,args);
    s.services.options=&options;
    stockworld::Script(s.L,"shift=false; mode.StartCommandMode('order',{name='RULEUCC_Move'})");
    e.type=MET_ButtonPress; e.keyCode=1; e.modifiers=8;
    Require(s.input.Handle(e,cursor),"Explicit Move");
    e.type=MET_ButtonRelease; e.modifiers=0;
    s.input.Handle(e,cursor);
    s.services.options=nullptr;
    stockworld::Script(s.L,"assert(issued.CommandType=='Move' and issued.Clear)");
    Require(feedback.Markers().size()==1,"Explicit order marker");
    auto immediate=render(now+2,.5f);
    std::printf("Order immediate difference %u\n",Changed(immediate,moved));
    Require(immediate==moved,"Equivalent explicit and queued marker");
    feedback.Advance(.71f);
    stockworld::Script(s.L,R"lua(
        markerId=AddCommandFeedbackBlip({
            MeshName='/meshes/game/flag02d_lod0.scm',
            TextureName='/meshes/game/flag02d_albedo.dds',
            UniformScale=0.5, Position=issued.Target.Position
        },0.7)
        assert(markerId>0)
    )lua");
    auto flag=render(now,1);
    stockworld::Script(s.L,"RemoveCommandFeedback(markerId)");
    auto removed=render(now,1);
    std::printf("Fallback flag %u removed %u\n",Changed(selected,flag),Changed(removed,selected));
    Require(flag!=selected && removed==selected,"Fallback mesh and removal");
    stockworld::Script(s.L,R"lua(
        local p=issued.Target.Position
        badge=AddCommandFeedback('/textures/ui/common/game/selection/selection_brackets_enemy.dds',
                                 0.35, -1, p[1], p[2], p[3], 1, 0, 0.7)
        assert(badge>0)
    )lua");
    Require(feedback.Markers().size()==1,"Texture marker");
    auto& tex=feedback.Markers().front().sprite;
    Require(tex && tex->width==254 && tex->height==254 && tex->border==1,"Stock texture and border");
    auto sprite=render(now,1);
    feedback.Advance(.25f);
    auto rotated=render(now,1);
    feedback.Advance(.46f);
    auto cleared=render(now,1);
    std::printf("Order sprite %u rotated %u expired %u\n",Changed(selected,sprite),
                Changed(sprite,rotated),Changed(cleared,selected));
    Require(sprite!=selected && rotated!=sprite && cleared==selected,"Rotated command texture");
    v.library.Verify();
}
} // namespace orderframe

int main(int argc,char** argv) {
    using namespace orderframe;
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
        std::fprintf(stderr,"Order frame failed at %s\n",e.what());
        return 1;
    }
}
