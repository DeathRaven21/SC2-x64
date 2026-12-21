#include "ParticlePools.h"
#include "ParticleServices.h"

namespace Moho {

bool ParticlePools::Initialize() {
    if (mInitialized) return true;
    auto* resources=ParticleServices::Resources();
    if (!resources) return false;
    mInitialized=true;
    for (int i=0;i<50;++i) mLarge.push_back(&mParticles.emplace_back(800));
    for (int i=0;i<400;++i) mSmall.push_back(&mParticles.emplace_back(100));
    auto* format=resources->GetVertexFormat(10);
    for (int i=0;i<100;++i) {
        auto& buffer=mTrails.emplace_back();
        if (!buffer.Initialize(format)) {
            Clear();
            return false;
        }
        mAvailable.insert(&buffer);
    }
    return true;
}

void ParticlePools::Clear() {
    mParticles.clear();
    mLarge.clear();
    mSmall.clear();
    mAvailable.clear();
    mTrails.clear();
    mInitialized=false;
}

void ParticlePools::ResetCache() {
    for (auto& buffer:mParticles) buffer.Reset();
}

ParticleBuffer* ParticlePools::Acquire(bool preferLarge) {
    auto& list=((preferLarge && !mLarge.empty()) || mSmall.empty()) ? mLarge : mSmall;
    if (list.empty()) return nullptr;
    auto* buffer=list.front();
    list.pop_front();
    return buffer;
}

void ParticlePools::Release(ParticleBuffer& buffer) {
    auto& list=buffer.Capacity()<=100 ? mSmall : mLarge;
    list.push_back(&buffer);
}

TrailBuffer* ParticlePools::AcquireTrail() {
    if (mAvailable.empty()) return nullptr;
    auto it=mAvailable.begin();
    auto* buffer=*it;
    mAvailable.erase(it);
    return buffer;
}

void ParticlePools::Release(TrailBuffer& buffer) {
    mAvailable.insert(&buffer);
}

} // namespace Moho
