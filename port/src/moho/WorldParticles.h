#pragma once
#include "ParticleBatch.h"

namespace Moho {
namespace draw { struct Camera; class SceneEffects; }

struct WorldParticleList {
    std::vector<SWorldParticle> particles;
    std::vector<WorldTrail> trails;
    std::vector<SWorldBeam> beams;
};

// The caller may cache one destination for repeated submissions to the same
// batch. The original pointer becomes invalid at Clear. A weak handle expires
// there and cannot extend a batch's lifetime past its borrowed pool.
template<class Batch>
class ParticleDestination {
    friend class CWorldParticles;
    std::weak_ptr<Batch> mBatch;
public:
    explicit operator bool() const { return !mBatch.expired(); }
    void Reset() { mBatch.reset(); }
};
using ParticleHandle=ParticleDestination<ParticleBatch>;
using TrailHandle=ParticleDestination<TrailBatch>;

struct IWorldParticles {                                                       // 0x1345950
    virtual void Clear()=0;
    virtual void AddBeam(const SWorldBeam&)=0;
    virtual void AddParticle(const SWorldParticle&,ParticleHandle* cache=nullptr)=0;
    virtual void AddTrail(const WorldTrail&,TrailHandle* cache=nullptr)=0;
    virtual void AddAll(const WorldParticleList&)=0;
    virtual void Draw(const draw::Camera&,bool underwater,int frame,float fraction)=0;
    virtual bool HasRefraction() const=0;
    virtual void ClearRefraction()=0;
    virtual void DrawRefraction(const draw::Camera&,int frame,float fraction,ID3DRenderTarget*)=0;
    virtual void SkipFrame()=0;
protected:
    IWorldParticles()=default;                                                 // 0x4bfb30
    ~IWorldParticles()=default;
};

// The render thread owns the singleton and its batches. Only the manager
// owns strong references to batches, which release pages in map order.
class CWorldParticles final : public IWorldParticles {                         // 0x134597c
    ParticlePools mPools;
    std::map<ParticleKey,std::shared_ptr<ParticleBatch>> mParticles,mRefraction;
    std::map<TrailKey,std::shared_ptr<TrailBatch>> mTrails;
    ParticleKey mParticleKey;
    ParticleBatch* mLastParticle=nullptr;
    TrailKey mTrailKey;
    TrailBatch* mLastTrail=nullptr;
    int mSkipped=0;
    BeamQueue mBeams;

    friend class draw::SceneEffects;
    // A scene can retain its own batches without replacing the process singleton.
    explicit CWorldParticles(draw::SceneEffects&) {}
    CWorldParticles();                                                         // 0x4bf0b0
    ~CWorldParticles();                                                        // 0x4bf250
public:
    static CWorldParticles& Get();                                              // 0x4c32d0
    void Shutdown();                                                           // 0x4bf610
    void ResetCache() { mPools.ResetCache(); }                                  // 0x4bf7c0

    void Clear() override;                                                     // 0x4c2e40
    void AddBeam(const SWorldBeam& b) override { mBeams.Add(b); }                // 0x4bfa00
    void AddParticle(const SWorldParticle&,ParticleHandle* cache=nullptr) override; // 0x4c26b0
    void AddTrail(const WorldTrail&,TrailHandle* cache=nullptr) override;         // 0x4c2b30
    void AddAll(const WorldParticleList&) override;                             // 0x4bfa20
    void Draw(const draw::Camera&,bool underwater,int frame,float fraction) override; // 0x4c30d0
    bool HasRefraction() const override { return !mRefraction.empty(); }         // 0x4c3210
    void ClearRefraction() override;                                            // 0x4c3220
    void DrawRefraction(const draw::Camera&,int frame,float fraction,ID3DRenderTarget*) override; // 0x4c3250
    void SkipFrame() override;                                                  // 0x4bfaf0

    std::size_t ParticleGroups() const { return mParticles.size(); }
    std::size_t RefractionGroups() const { return mRefraction.size(); }
    std::size_t TrailGroups() const { return mTrails.size(); }
    std::size_t BeamGroups() const { return mBeams.Groups().size(); }
    int Skipped() const { return mSkipped; }
    const ParticlePools& Pools() const { return mPools; }
};

void PARTICLES_ResetCache();                                                    // 0x4c32e0
void PARTICLES_Shutdown();                                                      // 0x4c32f0

} // namespace Moho
