#include "stock_frame_view.h"
#include "stock_build_input.h"
#include "../src/moho/SceneLights.h"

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

struct LitScene final : draw::SceneGeometry {
    View& view;
    draw::SceneLights& lights;
    LitScene(View& v,draw::SceneLights& l):view(v),lights(l) {}
    void Depth(const draw::Camera& c,gal::RenderTarget* fog,bool water,unsigned mask) override {
        view.scene.Depth(c,fog,water,mask);
    }
    bool ProjectDecals(const draw::Camera&,unsigned,draw::TerrainTargets&) override { return false; }
    void Opaque(const draw::Camera& c,const draw::TerrainTargets& targets) override {
        lights.Bind(view.library);
        view.scene.Opaque(c,targets);
    }
    void Blended(const draw::Camera& c,const draw::TerrainTargets& targets) override {
        lights.Bind(view.library);
        view.scene.Blended(c,targets);
    }
};

void Render(stockworld::Session& s) {
    View view(s,*renderer,*device);
    view.Focus(663,342,40);
    view.Prepare();
    draw::SceneLights lights;
    LitScene lit(view,lights);
    auto advance=[&] {
        int before=s.receiver.tick;
        do { s.client.Advance(); } while (before==s.receiver.tick);
        lights.Prepare(s.receiver,s.camera,1);
    };
    auto previous=s.client.onFrame;
    s.client.onFrame=[&](const SimFrame& f) {previous(f); lights.Apply(f);};

    // Both messages travel through the standard simulation and player frame.
    auto& commander=stockskirmish::Actor(s.sim,0);
    auto L=s.sim.mLua;
    Require(commander.Table().Push(),"Commander script object");
    lua_setglobal(L,"lightOwner");
    stockskirmish::Script(L,R"lua(
        local p=lightOwner:GetPosition()
        groundLight=CreateLight(p[1],p[2]+5,p[3],0,-1,0,18,0,0,.3,.3)
        jointLight=CreateAttachLight(lightOwner,2,12,1,0,-1,0)
    )lua");
    auto handle=[&](const char* name) {
        lua_getglobal(L,name);
        auto id=unsigned(lua_tonumber(L,-1));
        lua_pop(L,1);
        Require(id!=0,"Light handle");
        return id;
    };
    unsigned ground=handle("groundLight"),joint=handle("jointLight");
    auto capture=[&](bool terrain,bool units,const char* path=nullptr) {
        view.frame.time=s.receiver.tick*.1f;
        Require(view.scene.Update(s.receiver,ResourceManager::Get(),s.camera,1,{},
                                  units?lights.Lights():nullptr),"Unit lighting update");
        for (int i=0;i<3000 && !view.scene.Ready();++i) Sleep(2);
        Require(view.scene.Ready(),"Unit textures");
        auto& world=view.world;
        Require(view.target.Draw(*renderer,view.library,*device,view.gpu,*world.terrain,
                                 *world.environment,s.camera,view.frame,backdrop,{},&lit,
                                 terrain?lights.Lights():nullptr),"Light frame");
        Require(view.scene.Good(),"Lit unit drawing");
        return Readback(*renderer,view.target.Color(),path);
    };

    advance();
    auto* spot=lights.Find(ground);
    auto* bone=lights.Find(joint);
    Require(spot && spot->radius==18 && spot->affectsTerrain && bone && bone->radius==12 &&
            lights.DirectionCount()>=2,"Published lights");
    auto baseline=capture(false,false);
    auto terrain=capture(true,false);
    auto units=capture(false,true);
    auto all=capture(true,true,output);
    auto repeat=capture(true,true);
    auto* mesh=view.scene.Find(0);
    Require(mesh && mesh->Animated() && mesh->lights[0],"Lit commander");
    CAniPose sample(mesh->pose);
    auto point=VTransform::Load(sample.World(2)).position;
    Require(!std::memcmp(&point,&bone->position,sizeof point),"Light and mesh poses");
    auto groundDelta=Changed(baseline,terrain),unitDelta=Changed(baseline,units);
    auto drift=Changed(all,repeat);
    std::printf("Light tick %d nodes %u directions %u ground %u units %u both %u repeat %u\n",
                s.receiver.tick,lights.Count(),lights.DirectionCount(),groundDelta,
                unitDelta,Changed(baseline,all),drift);
    Require(groundDelta && unitDelta && Changed(all,terrain) && Changed(all,units) && !drift,
            "Visible and repeatable lighting");

    stockskirmish::Script(L,"DestroyAttachLight(lightOwner,jointLight)");
    advance();
    Require(!lights.Find(joint) && !DynamicLightPool::Get().Active(joint),"Attached removal");
    float fade=0;
    unsigned midpoint=0;
    for (int i=0;i<10 && lights.Find(ground);++i) {
        advance();
        auto* v=lights.Find(ground);
        if (v && !midpoint && v->radius>1 && v->radius<17) {
            fade=v->radius;
            auto fading=capture(true,true);
            midpoint=Changed(fading,capture(false,false));
        }
    }
    Require(midpoint && midpoint<Changed(baseline,all) && !lights.Count() && !lights.DirectionCount() &&
            !DynamicLightPool::Get().Active(ground),"Light expiration");
    auto cleared=capture(true,true);
    auto reference=capture(false,false);
    std::printf("Light expiry tick %d fade %g pixels %u retained %u\n",
                s.receiver.tick,fade,midpoint,Changed(cleared,reference));
    Require(!Changed(cleared,reference),"Retained lights");
    s.client.onFrame=std::move(previous);
    view.library.Verify();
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
        std::fprintf(stderr,"Light frame check failed at %s\n",e.what());
        return 1;
    }
}
