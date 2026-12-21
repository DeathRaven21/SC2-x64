#pragma once
#include "ParticleStream.h"
#include <list>
#include <set>

namespace Moho {

// The pool owns every buffer. Batches borrow them until expiry or Clear.
// Destroy all batches before clearing or destroying the pool.
class ParticlePools {
    std::list<ParticleBuffer> mParticles;
    std::list<ParticleBuffer*> mSmall,mLarge;
    std::list<TrailBuffer> mTrails;
    std::set<TrailBuffer*> mAvailable;
    bool mInitialized=false;
public:
    ParticlePools()=default;
    ParticlePools(const ParticlePools&)=delete;
    ParticlePools& operator=(const ParticlePools&)=delete;

    bool Initialize();                                                          // 0x4bf410
    void Clear();                                                               // 0x4bf610 after batch teardown
    void ResetCache();                                                          // 0x4bf7c0
    ParticleBuffer* Acquire(bool preferLarge);                                   // 0x4bf910
    void Release(ParticleBuffer&);                                               // 0x4bf970
    TrailBuffer* AcquireTrail();                                                // 0x4bf9b0
    void Release(TrailBuffer&);                                                  // 0x4bf9e0

    bool Initialized() const { return mInitialized; }
    std::size_t Count() const { return mParticles.size(); }
    std::size_t Small() const { return mSmall.size(); }
    std::size_t Large() const { return mLarge.size(); }
    std::size_t Trails() const { return mAvailable.size(); }
};

} // namespace Moho
