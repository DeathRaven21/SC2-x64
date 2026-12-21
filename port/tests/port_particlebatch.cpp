#include <type_traits>
#include "particle_stream_probe.h"
#include "../src/moho/ParticleBatch.h"
#include "particlebatch_fixture.h"

namespace batchtest {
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
template<class T> static void QueueTest(T a,T b) {
    std::vector<T> v;
    v.reserve(8);
    v.push_back(a);
    v.insert(v.begin(),b);
    v.insert(v.end(),b);
    v.insert(v.begin()+2,a);
    auto print=[](const T& item) {
        constexpr bool trail=std::is_same_v<T,WorldTrail>;
        float fields[trail ? 18 : 28];
        std::memcpy(fields,&item,sizeof(fields));
        Print(fields);
    };
    for (auto& item:v) print(item);
    v.erase(v.begin()+1,v.begin()+3);
    print(v.back());
}
static void QueueTests() {
    Random r{0x4c3440};
    Record a(r,1),b(r,2);
    QueueTest(CopyParticle(Particle(a)),CopyParticle(Particle(b)));
    QueueTest(CopyTrail(Trail(a)),CopyTrail(Trail(b)));
    Verify();
}

struct NativeWorld {
    ParticlePools pools;
    std::vector<ParticleBuffer*> particles;
    std::vector<TrailBuffer*> trails;
    NativeWorld() { Require(pools.Initialize()); }
    void Drain() {
        while (auto* p=pools.Acquire(false)) particles.push_back(p);
        while (auto* t=pools.AcquireTrail()) trails.push_back(t);
    }
    void Restore() {
        for (auto* p:particles) pools.Release(*p);
        for (auto* t:trails) pools.Release(*t);
        particles.clear();
        trails.clear();
    }
    void Verify() const {
        Require(pools.Small()==400 && pools.Large()==50 && pools.Trails()==100);
        render64::Verify();
    }
};

struct Native {
    NativeWorld& world;
    ParticleBatch p;
    TrailBatch t;
    Native(NativeWorld& w,const Record& r,U) : world(w),
        p(w.pools,*CD3DDevice::Get().GetShaders(),Particle(r)),
        t(w.pools,*CD3DDevice::Get().GetShaders(),Trail(r)) {}
    void Add(const Record& r) { p.Add(Particle(r)); t.Add(Trail(r)); }
    void Upload(float f) { p.Upload(f); t.Upload(f); }
    void Prune(float f) { p.Prune(f); t.Prune(f); }
    void Draw(int frame,bool refract,bool available) {
        Color color;
        bool particle=refract ? p.DrawRefraction(frame,available ? &color : nullptr) : p.Draw(frame);
        bool trail=t.Draw(frame);
        Drawn(particle,trail);
    }
    void Clear() { p.Clear(); t.Clear(); }
    void State() const {
        Pending(U(p.Pending().size()),p.Pending().data(),112);
        for (auto& page:p.Pages()) Page(page.First(),page.Written(),page.Buffer().Capacity());
        Pending(U(t.Pending().size()),t.Pending().data(),80);
        for (auto& page:t.Pages()) Page(page.First(),page.Written(),TrailBuffer::Capacity);
        Available(U(world.pools.Small()),U(world.pools.Large()),U(world.pools.Trails()));
    }
};
} // namespace batchtest

int main(int argc,char** argv) {
    stream64::Start();
    batchtest::QueueTests();
    auto rc=batchtest::Run<batchtest::Native,batchtest::NativeWorld>(argc,argv);
    stream64::Stop();
    return rc;
}
