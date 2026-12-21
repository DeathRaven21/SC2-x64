// Natural commander defeat from the stock Seton's Clutch matchup.
// Draw in a hidden target and compare each sample with the same camera,
// game time, light sources and terrain but without particle submissions.
#include "stock_frame_view.h"
#include "../src/moho/GroundDecalAtlas.h"
#include "../src/moho/GroundDecals.h"
#include "../src/moho/SceneEffects.h"
#include "../src/moho/SceneLights.h"
#include "../src/moho/VisionPass.h"

namespace deathframe {
using namespace stockframe;
const char* directory;
gal::DeviceD3D9* renderer;
CD3DDeviceResources* device;
constexpr float fraction=.625f;

struct Geometry final : draw::SceneGeometry {
    stockworld::Session& session;
    draw::VisionPass fog;
    draw::ScenePostProcess post;
    View view;
    draw::GroundDecals decals{*renderer,view.library,view.device,*view.world.terrain};
    draw::GroundDecalAtlas atlas;
    draw::SceneEffects effects{*renderer,view.library,view.device};
    draw::SceneLights lights;
    bool enabled=true;

    explicit Geometry(stockworld::Session& s)
        :session(s),view(s,*renderer,*device,[this](const gpg::Bdf& file) {
            Require(fog.ReadInfo(file),"Visibility");
        },"SC2_MP_001",&post) {
        BasicBDFLoadInterface io;
        Require(atlas.Load(io,Resolve(view.base+".decals.bdf").c_str()),"Ground decals");
    }

    bool ProjectDecals(const draw::Camera& c,unsigned head,draw::TerrainTargets& t) override {
        return decals.ProjectDecals(c,head,t,atlas);
    }
    void Depth(const draw::Camera& c,gal::RenderTarget* visibility,bool water,unsigned mask) override {
        view.scene.Depth(c,visibility,water,mask);
    }
    void Opaque(const draw::Camera& c,const draw::TerrainTargets& t) override {
        lights.Bind(view.library);
        view.scene.Opaque(c,t);
        if (enabled) Require(effects.Draw(c,true,fraction),"Underwater effects");
        else view.library.SetTime(float(session.receiver.tick)+fraction);
    }
    void Blended(const draw::Camera& c,const draw::TerrainTargets& t) override {
        lights.Bind(view.library);
        view.scene.Blended(c,t);
        if (enabled) Require(effects.Draw(c,false,fraction),"Above-water effects");
    }
    void Update(const SimFrame& frame) {
        lights.Apply(frame);
        Require(effects.Apply(frame),"Effect application");
        Require(decals.Apply(frame),"Visible decals");
    }

    void CheckWreckage() const {
        unsigned engineers=0,tanks=0;
        for (const auto& entry:session.receiver.Entries()) {
            auto* model=view.scene.Find(entry.first);
            if (!model || !model->resource) continue;
            const auto& name=model->resource->mName;
            engineers+=name.find("uul0002_wreckage01_")!=std::string::npos;
            tanks+=name.find("ucl0103_wreckage01_")!=std::string::npos;
        }
        std::printf("Visible wreckage engineers %u tanks %u\n",engineers,tanks);
        Require(engineers && tanks && view.scene.Find(0),"Visible combat models");
    }

    void Render(const char* label=nullptr) {
        auto& camera=session.camera;
        lights.Prepare(session.receiver,camera,fraction);
        view.Prepare(fraction,true,lights.Lights());
        auto ready=[&]{ return effects.Ready() && decals.Ready(); };
        for (int i=0;i<3000 && !ready();++i) Sleep(2);
        Require(ready(),"Texture timeout");
        draw::TerrainTargets t;
        Require(fog.Project(*renderer,view.library,session.receiver,camera,fraction,view.frame,t),
                "Visibility projection");
        Snapshot base;
        if (label) {
            enabled=false;
            view.Draw(this,t,lights.Lights());
            base=Readback(*renderer,view.target.Color(),nullptr);
        }
        enabled=true;
        auto start=effects.Counts();
        view.Draw(this,t,lights.Lights());
        Require(effects.Refract(camera,fraction,view.target.Color(),view.target.DepthStencil()),
                "Refraction");
        if (!label) return;
        auto path=std::string(directory)+"/"+label+".png";
        auto color=Readback(*renderer,view.target.Color(),path.c_str());
        Require(color.size()==base.size(),"Comparison dimensions");
        unsigned changed=0;
        for (size_t i=0;i<color.size();++i)
            if ((color[i]^base[i])&0xffffffu) ++changed;
        auto end=effects.Counts();
        auto particles=end.particleQuads-start.particleQuads;
        auto refracted=end.refractions-start.refractions;
        std::printf("Combat %s tick %d changed %u quads %llu refractions %llu lights %u\n",
                    label,session.receiver.tick,changed,particles,refracted,lights.Count());
        Require(changed && particles && end.draws>start.draws,"Visible particle rendering");
        if (!std::strcmp(label,"combat")) CheckWreckage();
        else Require(!view.scene.Find(0) && refracted,"Commander removed and blast refracted");
        if (!std::strcmp(label,"blast")) Require(lights.Count()>0,"Explosion light");
    }
};

void Observe(Sim& sim,freshproduction::LocalClient& client) {
    VisionDB vision(float(sim.mMap->Width()),float(sim.mMap->Height()));
    stockworld::Session session(sim,client);
    session.receiver.vision=&vision;
    Geometry scene(session);
    session.Prepare("",[&](const SimFrame& f){ scene.Update(f); });
    auto at=stockskirmish::Actor(sim,0).GetPosition();
    scene.view.Focus(at.x,at.z,125);
    int death=0;
    while (!sim.mStopped && !sim.mOthersEjected && sim.mTick<5500) {
        SIM_Control(sim).mCameras={session.camera};
        client.Advance();
        if (!death && !session.receiver.FindUnit({0})) death=sim.mTick;
        const int phase=death?sim.mTick-death:-1;
        if (sim.mTick==4260) scene.Render("combat");
        else if (phase==9) scene.Render("blast");
        else if (phase==37) scene.Render("fireball");
        else if (phase==145) scene.Render("smoke");
        // Keep the effect queue below its six skipped updates cutoff during
        // combat. Receiving every tick also preserves beam endpoint ordering.
        else if ((sim.mTick>=4210 || death) && sim.mTick%4==0) scene.Render();
    }
    Require(death && sim.mStopped && sim.mOthersEjected && sim.mTick>=death+145,
            "Completed stock skirmish");
    std::printf("Commander lost %d final %d\n",death,sim.mTick);
    scene.view.library.Verify();
}
} // namespace deathframe

int main(int argc,char** argv) {
    using namespace deathframe;
    if (argc!=4) return 2;
    try {
        std::setvbuf(stdout,nullptr,_IONBF,0);
        directory=argv[3];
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
        return stockskirmish::Run(true,Observe,argv[1],argv[2],device,false);
    } catch (const std::exception& e) {
        std::fprintf(stderr,"Death frame failed at %s\n",e.what());
        return 1;
    }
}
