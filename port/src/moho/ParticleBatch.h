#pragma once
#include "ParticleDraw.h"
#include "ParticlePools.h"

namespace Moho {

SWorldParticle CopyParticle(const SWorldParticle&);                              // 0x4c9ae0

class ParticleBatch {
    ParticleProgram mProgram;
    std::vector<SWorldParticle> mPending;
    std::list<ParticlePage> mPages;
    ParticlePools& mPools;
public:
    ParticleBatch(ParticlePools& pools,ShaderBindings& shaders,const SWorldParticle& p)
        : mProgram(shaders,p),mPools(pools) {}                                    // 0x4c01b0
    ParticleBatch(const ParticleBatch&)=delete;
    ParticleBatch& operator=(const ParticleBatch&)=delete;
    ~ParticleBatch() { Clear(); }                                                // 0x4c0d00
    void Clear();                                                               // 0x4c0e10
    void Prune(float time);                                                     // 0x4c0ef0
    void Upload(float time);                                                    // 0x4c1000
    void Add(const SWorldParticle& p) { mPending.push_back(CopyParticle(p)); }    // 0x4c11c0
    bool DrawRefraction(int frame,ID3DRenderTarget*);                            // 0x4c1460
    bool Draw(int frame);                                                       // 0x4c1580

    const auto& Pending() const { return mPending; }
    const auto& Pages() const { return mPages; }
};

class TrailBatch {
    TrailProgram mProgram;
    std::vector<WorldTrail> mPending;
    std::list<TrailPage> mPages;
    ParticlePools& mPools;
public:
    TrailBatch(ParticlePools& pools,ShaderBindings& shaders,const WorldTrail& t)
        : mProgram(shaders,t),mPools(pools) {}                                    // 0x4c1a80
    TrailBatch(const TrailBatch&)=delete;
    TrailBatch& operator=(const TrailBatch&)=delete;
    ~TrailBatch() { Clear(); }                                                   // 0x4c2010
    void Clear();                                                               // 0x4c20f0
    void Prune(float time);                                                     // 0x4c2190
    void Upload(float time);                                                    // 0x4c2260
    void Add(const WorldTrail& t) { mPending.push_back(CopyTrail(t)); }            // 0x4c23d0
    bool Draw(int frame);                                                       // 0x4c25c0

    const auto& Pending() const { return mPending; }
    const auto& Pages() const { return mPages; }
};

} // namespace Moho
