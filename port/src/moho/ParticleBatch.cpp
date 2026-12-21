#include "ParticleBatch.h"
#include "ParticleServices.h"
#include "../gpg/FloatMath.h"
#include <limits>

namespace Moho {
namespace {

template<class Page,class Time>
void Expire(ParticlePools& pools,std::list<Page>& pages,Time time) {
    for (auto it=pages.begin();it!=pages.end();) {
        if (it->Expired(time)) {
            pools.Release(it->Buffer());
            it=pages.erase(it);
        } else ++it;
    }
}

template<class Page,class Program>
bool DrawPages(std::list<Page>& pages,const Program& program) {
    if (pages.empty() || !program.Ready()) return false;
    auto& device=CD3DDevice::Get();
    auto* shaders=ParticleServices::Shaders();
    auto* renderer=device.GetRenderer();
    if (!shaders || !renderer) return false;
    Activate(*shaders,*renderer,program);
    for (auto& page:pages) page.Draw();
    return true;
}
} // namespace

SWorldParticle CopyParticle(const SWorldParticle& p) {
    using gpg::LoadX87;
    auto load=[](gpg::Vector3 v) {
        return gpg::Vector3{LoadX87(v.x),LoadX87(v.y),LoadX87(v.z)};
    };
    SWorldParticle out;
    out.scale=LoadX87(p.scale);
    out.position=load(p.position);
    out.velocity=load(p.velocity);
    out.acceleration=load(p.acceleration);
    out.startTime=LoadX87(p.startTime);
    out.lifetime=LoadX87(p.lifetime);
    for (int i=0;i<10;++i) out.parameters[i]=LoadX87(p.parameters[i]);
    for (int i=0;i<6;++i) out.extra[i]=LoadX87(p.extra[i]);
    for (int i=0;i<3;++i) out.textures[i]=p.textures[i];
    out.first=p.first;
    out.second=p.second;
    out.blend=p.blend;
    out.z=p.z;
    out.flags[0]=p.flags[0];
    out.flags[1]=p.flags[1];
    return out;
}

void ParticleBatch::Clear() {
    for (auto& page:mPages) mPools.Release(page.Buffer());
    mPages.clear();
    mPending.clear();
}

void ParticleBatch::Prune(float time) {
    // CVTTSS2SI truncates toward zero and produces INT_MIN on overflow or NaN.
    int frame=time>=-0x1p31f && time<0x1p31f ? int(time) : (std::numeric_limits<int>::min)();
    Expire(mPools,mPages,frame);
}

void ParticleBatch::Upload(float time) {
    time=gpg::LoadX87(time);
    std::size_t next=0;
    if (!mPages.empty()) mPages.back().Upload(time,mPending,next);
    while (next<mPending.size()) {
        bool large=mPending.size()-next>=800 || mPages.size()>=2;
        auto* buffer=mPools.Acquire(large);
        if (!buffer) break;
        mPages.emplace_back(*buffer).Upload(time,mPending,next);
    }
    mPending.clear();
}

bool ParticleBatch::DrawRefraction(int frame,ID3DRenderTarget* target) {
    auto& device=CD3DDevice::Get();
    auto* shaders=ParticleServices::Shaders();
    auto* renderer=device.GetRenderer();
    if (!shaders || !renderer) return false;
    BindRefraction(*shaders,*renderer,mProgram,target);
    return Draw(frame);
}

bool ParticleBatch::Draw(int frame) {
    Prune(float(frame));
    Upload(float(frame));
    return DrawPages(mPages,mProgram);
}

void TrailBatch::Clear() {
    for (auto& page:mPages) mPools.Release(page.Buffer());
    mPages.clear();
    mPending.clear();
}

void TrailBatch::Prune(float time) {
    Expire(mPools,mPages,time);
}

void TrailBatch::Upload(float time) {
    time=gpg::LoadX87(time);
    if (!mPages.empty()) mPages.back().Upload(time,mPending);
    while (!mPending.empty()) {
        auto* buffer=mPools.AcquireTrail();
        if (!buffer) {
            mPending.clear();
            break;
        }
        mPages.emplace_back(*buffer).Upload(time,mPending);
    }
}

bool TrailBatch::Draw(int frame) {
    Prune(float(frame));
    Upload(float(frame));
    return DrawPages(mPages,mProgram);
}

} // namespace Moho
