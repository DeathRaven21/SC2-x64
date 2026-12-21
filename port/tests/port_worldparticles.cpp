#include "particle_stream_probe.h"
#include "../src/moho/WorldParticles.h"
#include "../src/moho/Camera.h"
#include "../src/moho/D3DDeviceResources.h"
#include "../src/moho/D3DViewport.h"
#include "worldparticles_fixture.h"

namespace worldtest {
using namespace stream64;

static SWorldParticle Particle(const Record& r) {
    SWorldParticle p;
    std::memcpy(static_cast<void*>(&p),r.values,112);
    for (U j=0;j<3;++j) p.textures[j]=tex[r.textures[j]];
    p.first=r.features;
    p.blend=SWorldParticle::BlendMode(r.blend);
    p.z=SWorldParticle::ZMode(r.depth);
    p.flags[0]=r.drag;
    p.flags[1]=r.distortion;
    return p;
}
static WorldTrail Trail(const Record& r) {
    WorldTrail t;
    std::memcpy(static_cast<void*>(&t),r.values,80);
    for (U j=0;j<2;++j) t.textures[j]=tex[r.textures[j]];
    t.blend=SWorldBeam::BlendMode(r.blend);
    return t;
}

static SWorldBeam MakeBeam(const BeamData& b) {
    SWorldBeam beam;
    std::memcpy(static_cast<void*>(&beam),b.values,sizeof(b.values));
    for (U j=0;j<2;++j) {
        beam.textures[j]=tex[b.texture[j]];
        beam.textureParameters[j]=b.parameters[j];
    }
    beam.textureRepeat=b.repeat;
    beam.blend=SWorldBeam::BlendMode(b.blend);
    beam.separateEnd=b.separate;
    return beam;
}

template<class Key> static void CheckMap() {
    std::map<Key,U> batches;
    for (U i=0;i<39;++i) {
        Key key;
        key.order=float(17*i%31);
        auto [it,added]=batches.emplace(key,i);
        Require(added==(i<31) && it->second==i%31);
    }
    for (auto it=batches.begin();it!=batches.end();++it) Print(it->second);
    for (auto it=batches.rbegin();it!=batches.rend();++it) Print(it->second);
    auto last=std::next(batches.begin(),13);
    Require(batches.erase(batches.begin(),last)==last);
    auto first=std::next(last,6);
    Require(batches.erase(first,batches.end())==batches.end());
    for (auto& pair:batches) Print(pair.second);
    batches.clear();
    Require(batches.empty());
}

struct ShutdownIndices final : ID3DIndexSheet {
    ~ShutdownIndices() override { std::printf("Q "); }
    U GetCount() const override { std::abort(); }
    void Bind() override { std::abort(); }
    void Unbind() override { std::abort(); }
};
struct Client final : ID3DDeviceClient {
    void Refresh(bool,const WindowRect*) override { std::abort(); }
    void OnDeviceCreated(bool) override { std::abort(); }
    void OnDeviceLost(bool final) override { Require(final); DeviceShutdown(); }
    void Render() override { std::abort(); }
};

struct Native {
    CWorldParticles& manager=CWorldParticles::Get();
    IWorldParticles& world=manager;
    ParticleHandle particle[2];
    TrailHandle trail[2];
    draw::Camera camera;
    Native() {
        CheckMap<ParticleKey>();
        CheckMap<TrailKey>();
        Require(&CWorldParticles::Get()==&manager && !manager.Pools().Initialized());
    }
    void Setup(const float* matrix,float water,bool beams) {
        ParticleCommands::waterSurface=water;
        ParticleCommands::beams=beams;
        std::memcpy(static_cast<void*>(&camera.matrices.viewProjection),matrix,64);
    }
    void Beam(const BeamData& b) { world.AddBeam(MakeBeam(b)); }
    void Add(const Record& r,U slot) {
        world.AddParticle(Particle(r),slot ? particle+slot-1 : nullptr);
        world.AddTrail(Trail(r),slot ? trail+slot-1 : nullptr);
        for (U i=0;i<2;++i) Destinations(bool(particle[i]),bool(trail[i]));
    }
    void All(const std::vector<Record>& records,const std::vector<BeamData>& beams) {
        WorldParticleList items;
        for (auto& r:records) {
            items.particles.push_back(Particle(r));
            items.trails.push_back(Trail(r));
        }
        for (auto& b:beams) items.beams.push_back(MakeBeam(b));
        world.AddAll(items);
    }
    void State() const {
        GroupCounts(U(manager.ParticleGroups()),U(manager.RefractionGroups()),U(manager.TrailGroups()),
                    U(manager.BeamGroups()),U(manager.Skipped()),world.HasRefraction());
        auto& pools=manager.Pools();
        Available(U(pools.Small()),U(pools.Large()),U(pools.Trails()));
    }
    void Refract(int f,float t,bool target) {
        Color color;
        world.DrawRefraction(camera,f,t,target ? &color : nullptr);
    }
    void Draw(bool underwater,int f,float t) { world.Draw(camera,underwater,f,t); }
    void Skip() { world.SkipFrame(); }
    void ClearRefraction() { world.ClearRefraction(); }
    void Clear() {
        world.Clear();
        for (U i=0;i<2;++i) Require(!particle[i] && !trail[i]);
    }
    void Verify() const { render64::Verify(); }
    void Reset(bool throughDevice) {
        if (!throughDevice) return PARTICLES_ResetCache();
        CDiskWatchHost watch;
        D3DResourceCalls calls;
        calls.watch=&watch;
        CD3DDeviceResources pool(calls);
        pool.ResetCache();
        bool called=false;
        calls.resetCache=[&] { called=true; };
        CD3DDeviceResources injected(calls);
        injected.ResetCache();
        Require(called);
    }
    void Shutdown() { PARTICLES_Shutdown(); }
    void Finish() {
        QuadBuffers::Get().ResetIndices(std::make_unique<ShutdownIndices>());
        Client client;
        CD3DDevice::Get().mClient=&client;
        ShutdownGraphics();
        Require(!CD3DDevice::Get().GetRenderer() && !manager.Pools().Initialized());
        CD3DDevice::Get().mClient=nullptr;
        world.Draw(camera,true,0,0);
        world.DrawRefraction(camera,0,0,nullptr);
        world.AddParticle({});
        world.AddTrail({});
        Require(!manager.Pools().Initialized());
        ShutdownGraphics();
    }
};
} // namespace worldtest

int main(int argc,char** argv) {
    Moho::PARTICLES_ResetCache();
    Moho::ShutdownGraphics();
    stream64::Start();
    auto result=worldtest::RunWorld<worldtest::Native>(argc,argv);
    stream64::Stop();
    return result;
}
