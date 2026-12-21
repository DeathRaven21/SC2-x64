#include "particle_stream_probe.h"
#include "../src/moho/ParticlePools.h"
#include "particlepools_fixture.h"

namespace pooltest {
using namespace stream64;
struct NativePools {
    ParticlePools pools;
    void Initialize() { Require(pools.Initialize()); }
    void ResetCache() { pools.ResetCache(); }
    void Clear() { pools.Clear(); }
    ParticleBuffer* Acquire(bool large) { return pools.Acquire(large); }
    TrailBuffer* Trail() { return pools.AcquireTrail(); }
    void Release(ParticleBuffer* p) { pools.Release(*p); }
    void ReleaseTrail(TrailBuffer* p) { pools.Release(*p); }
    U Capacity(ParticleBuffer* p) { return p->Capacity(); }
    void Draw(ParticleBuffer* p) { p->Draw(1,3); }
    void State() {
        std::printf("P%u/%u/%u/%u/%u ",pools.Initialized(),U(pools.Count()),U(pools.Small()),
                    U(pools.Large()),U(pools.Trails()));
    }
};
} // namespace pooltest
int main(int argc,char** argv) {
    stream64::Start();
    int result=pooltest::Run<pooltest::NativePools>(argc,argv);
    stream64::Stop();
    return result;
}
