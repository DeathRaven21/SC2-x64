#include "stock_world_input.h"
#include "terrain_frame_native.h"
#include "../src/moho/SceneEffects.h"
#include "../src/moho/EffectManager.h"

namespace effectframe {
using namespace terrainframe;
gal::DeviceD3D9* renderer;
CD3DDeviceResources* device;
const char* output;
bool combat;

struct Geometry final : draw::SceneGeometry {
    draw::SceneEffects effects;
    Library& library;
    bool enabled=false;
    int tick=0;
    static constexpr float fraction=.625f;
    explicit Geometry(Library& l):effects(*renderer,l,*device),library(l) {}
    bool ProjectDecals(const draw::Camera&,unsigned,draw::TerrainTargets&) override { return false; }
    void Depth(const draw::Camera&,gal::RenderTarget*,bool,unsigned) override {}
    void Opaque(const draw::Camera& camera,const draw::TerrainTargets&) override {
        if (enabled) effects.Draw(camera,true,fraction);
        else library.SetTime(tick+fraction);
    }
    void Blended(const draw::Camera& camera,const draw::TerrainTargets&) override {
        if (enabled) effects.Draw(camera,false,fraction);
    }
};

unsigned Changed(const Snapshot& a,const Snapshot& b) {
    Require(a.size()==b.size(),"Frame dimensions");
    unsigned count=0;
    for (size_t i=0;i<a.size();++i) count+=a[i]!=b[i];
    return count;
}

void Observe(Sim& sim,freshproduction::LocalClient& client) {
    World world("SC2_MP_001");
    Library library;
    TerrainRenderData gpu;
    Require(gpu.Upload(*world.terrain,*renderer,*device,library),"Terrain upload");
    draw::TerrainView target;
    Require(target.Resize(*renderer,width,height),"Targets");
    Geometry geometry(library),isolated(library);
    auto& effects=geometry.effects;
    const auto& c=effects.Counts();
    auto start=stockskirmish::Actor(sim,0).GetPosition();
    draw::Camera observer;
    observer.SetViewport({0,0},{1366,768});
    observer.SetOrthographic(160,90,1,512);
    observer.SetLookAt({start.x,start.y+88,start.z},start,{0,0,-1});
    SIM_Control(sim).mCameras={observer};
    draw::TerrainFrame frame;
    CameraImpl controller(world.map->Width(),world.map->Height());
    auto center=start;
    ConfigureWorldCamera(controller,*world.map,{0,0},{float(width),float(height)},&center,
                         combat?95.f:45.f);
    frame.focusDistance=controller.EyeRange();
    auto& camera=controller.View();
    auto render=[&](Geometry& pass,bool enabled,bool refract=true) {
        pass.enabled=enabled;
        Require(target.Draw(*renderer,library,*device,gpu,*world.terrain,*world.environment,
                            camera,frame,backdrop,{},&pass),"Terrain composition");
        if (enabled && refract)
            Require(pass.effects.Refract(camera,Geometry::fraction,target.Color(),target.DepthStencil()),
                    "Refraction");
        Require(pass.effects.Good(),"Effect draw");
    };
    auto capture=[&](Geometry& pass,bool enabled,const char* path=nullptr,bool refract=true) {
        render(pass,enabled,refract);
        return Readback(*renderer,target.Color(),path);
    };
    unsigned captures=0,separate=0,refracted=0;
    client.onFrame=[&](const SimFrame& f) {
        Require(effects.Apply(f),"Player update");
        isolated.tick=geometry.tick=f.mTick;
        frame.time=(f.mTick+Geometry::fraction)*.1f;
        // An isolated second renderer receives just the live beam or trail
        // records. Retain the update cadence so endpoints and expiry agree.
        SimFrame split;
        split.mTick=f.mTick;
        split.mTickComplete=f.mTickComplete;
        if (auto& p=f.mWorldParticles) {
            split.mWorldParticles=std::make_shared<WorldParticleList>();
            if (combat) split.mWorldParticles->trails=p->trails;
            else split.mWorldParticles->beams=p->beams;
        }
        Require(isolated.effects.Apply(split),"Isolated player update");
        bool compare=!combat ? (f.mTick==60 || f.mTick==150 || f.mTick==240) :
                     f.mTick>1300 && f.mWorldParticles && !f.mWorldParticles->particles.empty() &&
                     !f.mWorldParticles->trails.empty() && captures<4;
        if (!compare) {
            if (!(f.mTick%4)) {
                render(geometry,true);
                render(isolated,true);
            }
            return;
        }
        auto ready=[&] { return effects.Ready() && isolated.effects.Ready(); };
        for (int i=0;i<3000 && !ready();++i) Sleep(2);
        Require(ready(),"Effect textures");
        auto prior=c;
        auto base=capture(geometry,false);
        auto image=capture(geometry,true,combat || f.mTick==60 ? output : nullptr);
        auto current=c;
        auto repeat=capture(geometry,true);
        auto changed=Changed(base,image),drift=Changed(image,repeat);
        auto only=Changed(base,capture(isolated,true));
        auto bend=effects.HasRefraction()?Changed(image,capture(geometry,true,nullptr,false)):0;
        auto particles=current.particleQuads-prior.particleQuads;
        auto trails=current.trailQuads-prior.trailQuads;
        auto beams=current.beamQuads-prior.beamQuads;
        std::printf("Sample %d particles %llu trails %llu beams %llu changed %u repeat %u isolated %u refracted %u\n",
                    f.mTick,particles,trails,beams,changed,drift,only,bend);
        Require(!drift,"Identical clock and effects");
        ++captures;
        separate+=only!=0;
        refracted+=bend!=0;
    };
    if (combat) {
        while (!sim.mStopped && sim.mTick<5300 && captures<4) client.Advance();
    } else stockpower::Build(sim,*static_cast<RRuleGameRulesImpl*>(sim.mRules),client);
    client.onFrame={};
    std::printf("Totals particles %llu trails %llu beams %llu draws %llu refractions %llu isolated %u refracted %u\n",
                c.particles,c.trails,c.beams,c.draws,c.refractions,separate,refracted);
    Require(captures==(combat?4:3) && separate && c.particles && (combat?c.trails:c.beams),
            "Particle and isolated effect samples");

    if (!combat) {
        // The normal power build has no refraction. Place the supplied UEF
        // heavy gauss launch distortion through the effect manager in a
        // separate step, after both generators have been completed.
        auto point=start;
        point.y+=4;
        const char* id="/effects/emitters/weapons/uef/heavygauss05/launch/w_u_hvg05_l_09_distort_emit.bp";
        Require(sim.mEffects && sim.mEffects->CreateAt(point,{0,1,0},id,-1,false),
                "UEF distortion emitter");
        Geometry distortion(library);
        unsigned sampled=0;
        client.onFrame=[&](const SimFrame& f) {
            SimFrame split;
            split.mTick=distortion.tick=f.mTick;
            split.mTickComplete=f.mTickComplete;
            frame.time=(f.mTick+Geometry::fraction)*.1f;
            if (const auto& p=f.mWorldParticles) {
                split.mWorldParticles=std::make_shared<WorldParticleList>();
                for (const auto& particle:p->particles)
                    if (int(particle.blend)==5) split.mWorldParticles->particles.push_back(particle);
            }
            Require(distortion.effects.Apply(split),"Distortion update");
            if (!distortion.effects.HasRefraction()) return;
            for (int i=0;i<3000 && !distortion.effects.Ready();++i) Sleep(2);
            Require(distortion.effects.Ready(),"Distortion textures");
            auto plain=capture(distortion,true,nullptr,false);
            auto image=capture(distortion,true);
            auto delta=Changed(image,plain);
            auto drift=Changed(image,capture(distortion,true));
            std::printf("Placed distortion %d particles %llu changed %u repeat %u\n",
                        f.mTick,distortion.effects.Counts().particles,delta,drift);
            Require(!drift,"Distortion at fixed clock");
            sampled+=delta!=0;
        };
        for (int i=0;i<11 && !sampled;++i) client.Advance();
        client.onFrame={};
        Require(sampled>0,"Refraction of terrain");
    }
    library.Verify();
}
} // namespace effectframe

int main(int argc,char** argv) {
    using namespace effectframe;
    if (argc!=5 || (std::strcmp(argv[4],"--combat") && std::strcmp(argv[4],"--build"))) return 2;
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
        combat=!std::strcmp(argv[4],"--combat");
        return stockskirmish::Run(combat,Observe,argv[1],argv[2],device,false);
    } catch (const std::exception& e) {
        std::fprintf(stderr,"World effects check failed at %s\n",e.what());
        return 1;
    }
}
