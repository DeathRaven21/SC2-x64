#include "WorldParticles.h"
#include "Camera.h"
#include "ParticleServices.h"
#include "ParticleCommands.h"
#include "../gpg/FloatMath.h"

namespace Moho {
namespace {
// Reset and shutdown can run with no world installed. Neither should create
// a new world or touch the singleton after its static destructor has run.
CWorldParticles* active=nullptr;

template<class Map>
void DeleteBatches(Map& groups) {
    for (auto& group:groups) group.second.reset();
    groups.clear();
}

template<class Map,class Record>
const auto& GetBatch(ParticlePools& pools,Map& groups,const typename Map::key_type& key,
                     const Record& record) {
    auto it=groups.find(key);
    if (it==groups.end()) {
        using Batch=typename Map::mapped_type::element_type;
        auto batch=std::make_shared<Batch>(pools,*ParticleServices::Shaders(),record);
        it=groups.emplace(key,std::move(batch)).first;
    }
    return it->second;
}

void SetConstants(const draw::Camera& camera,int frame,float fraction) {
    auto* shaders=ParticleServices::Shaders();
    shaders->SetViewProjection(camera.matrices.viewProjection);
    shaders->SetTime(float(frame)+fraction);
}

template<class Map>
void DrawGroups(Map& groups,bool underwater,int frame) {
    for (auto& [key,batch]:groups) {
        // A group exactly on the water surface participates in both passes.
        if (underwater) {
            if (key.order>ParticleCommands::waterSurface) break;
        } else if (ParticleCommands::waterSurface>key.order) continue;
        batch->Draw(frame);
    }
}
} // namespace

CWorldParticles& CWorldParticles::Get() {
    static CWorldParticles instance;                                            // 0x18cd430
    return instance;
}

CWorldParticles::CWorldParticles() {
    // Ensure our GPU owners are destroyed before the device singleton.
    (void)CD3DDevice::Get();
    active=this;
}

CWorldParticles::~CWorldParticles() {
    if (active==this) active=nullptr;
    Shutdown();
}

void CWorldParticles::Clear() {
    mParticleKey=ParticleKey{};
    mLastParticle=nullptr;
    DeleteBatches(mParticles);
    DeleteBatches(mRefraction);
    mTrailKey=TrailKey{};
    mLastTrail=nullptr;
    DeleteBatches(mTrails);
    mBeams.Clear();
}

void CWorldParticles::Shutdown() {
    Clear();
    mPools.Clear();
    mSkipped=0;
}

void CWorldParticles::AddParticle(const SWorldParticle& p,ParticleHandle* cache) {
    if (mSkipped>5 || !ParticleServices::Shaders() || !mPools.Initialize()) return;
    if (cache) {
        if (auto batch=cache->mBatch.lock()) {
            batch->Add(p);
            return;
        }
    }
    ParticleKey key(p);
    if (int(key.blend)==5) {
        GetBatch(mPools,mRefraction,key,p)->Add(p);
        return;
    }
    // Only the map lookup path populates the caller's destination.
    if (mLastParticle && key==mParticleKey) {
        mLastParticle->Add(p);
        return;
    }
    const auto& batch=GetBatch(mPools,mParticles,key,p);
    batch->Add(p);
    mParticleKey=key;
    mLastParticle=batch.get();
    if (cache) cache->mBatch=batch;
}

void CWorldParticles::AddTrail(const WorldTrail& t,TrailHandle* cache) {
    if (mSkipped>5 || !ParticleServices::Shaders() || !mPools.Initialize()) return;
    if (cache) {
        if (auto batch=cache->mBatch.lock()) {
            batch->Add(t);
            return;
        }
    }
    TrailKey key(t);
    if (mLastTrail && key==mTrailKey) {
        mLastTrail->Add(t);
        return;
    }
    const auto& batch=GetBatch(mPools,mTrails,key,t);
    batch->Add(t);
    mTrailKey=key;
    mLastTrail=batch.get();
    if (cache) cache->mBatch=batch;
}

void CWorldParticles::AddAll(const WorldParticleList& list) {
    for (auto& p:list.particles) AddParticle(p);
    for (auto& t:list.trails) AddTrail(t);
    for (auto& b:list.beams) AddBeam(b);
}

void CWorldParticles::Draw(const draw::Camera& camera,bool underwater,int frame,float fraction) {
    if (!ParticleServices::Shaders() || !mPools.Initialize()) return;
    mSkipped=0;
    SetConstants(camera,frame,fraction);
    if (!underwater) mBeams.Draw(gpg::LoadX87(fraction));
    DrawGroups(mParticles,underwater,frame);
    DrawGroups(mTrails,underwater,frame);
}

void CWorldParticles::ClearRefraction() {
    for (auto& group:mRefraction) group.second->Clear();
}

void CWorldParticles::DrawRefraction(const draw::Camera& camera,int frame,float fraction,
                                     ID3DRenderTarget* target) {
    if (!ParticleServices::Shaders() || !mPools.Initialize()) return;
    SetConstants(camera,frame,fraction);
    for (auto& group:mRefraction) group.second->DrawRefraction(frame,target);
}

void CWorldParticles::SkipFrame() {
    mSkipped=int(std::uint32_t(mSkipped)+1u);
    mBeams.Clear();
}

void PARTICLES_ResetCache() {
    if (active) active->ResetCache();
}

void PARTICLES_Shutdown() {
    if (active) active->Shutdown();
    TrailBuffer::ResetIndices();                                               // 0x18cd428
}

} // namespace Moho
