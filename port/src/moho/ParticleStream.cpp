#include "ParticleStream.h"
#include "ParticleServices.h"
#include "../gpg/FloatMath.h"
#include <algorithm>

namespace Moho {
namespace {

using gpg::LoadX87;

// 0x18cd428 is separate from QuadBuffers. Trails use the end of a reversed
// index sheet so the last quad submitted is the first one drawn.
std::unique_ptr<ID3DIndexSheet> defaultIndices;                                    // 0x1065450

gpg::Vector3 Load(gpg::Vector3 v) {
    return {LoadX87(v.x),LoadX87(v.y),LoadX87(v.z)};
}

ParticleBuffer::Instance Pack(const SWorldParticle& p,float start) {
    const auto& a=p.parameters;
    const auto& b=p.extra;
    auto x=Load(p.position),v=Load(p.velocity),g=Load(p.acceleration);
    float rate=(a[6]-a[5])*(1.0f/p.lifetime);
    float inv=1.0f/p.scale;
    return {{
        x.x,x.y,x.z,LoadX87(a[7]),
        LoadX87(a[5]),rate,LoadX87(b[1]),LoadX87(b[2]),
        v.x,v.y,v.z,LoadX87(a[8]),
        g.x,g.y,g.z,start,
        LoadX87(p.lifetime),LoadX87(a[0]),LoadX87(a[1]),LoadX87(a[2]),
        LoadX87(a[4]),LoadX87(a[3]),p.scale,inv,inv*inv,
        LoadX87(b[3]),LoadX87(b[4]),LoadX87(b[0]),LoadX87(b[5])
    }};
}

TrailBuffer::Vertex Pack(const WorldTrail& t,int end,bool flipped) {
    auto dir=t.direction[end];
    if (flipped) dir={-dir.x,-dir.y,-dir.z};
    else dir=Load(dir);
    return {Load(t.position[end]),dir,t.startTime[end],t.lifetime,t.parameters[end],
            t.parameter,0.0f,flipped ? 1.0f : 0.0f,t.time};
}

} // namespace

bool TrailBuffer::CreateIndices(ID3DDeviceResources& resources) {
    auto& trailIndices=ParticleServices::Trail(defaultIndices);
    auto* sheet=resources.CreateIndexSheet(0,MaxQuads*6);
    if (sheet!=trailIndices.get()) trailIndices.reset(sheet);
    if (!sheet) return false;
    auto count=sheet->GetCount();
    auto* dest=count>=MaxQuads*6
        ? static_cast<std::uint16_t*>(sheet->Lock(0,count,true,false)) : nullptr;
    if (!dest) {
        trailIndices.reset();
        return false;
    }
    for (std::uint32_t i=0;i<MaxQuads;++i) {
        auto* quad=dest+(MaxQuads-1-i)*6;
        for (auto k:{0u,1u,2u,0u,2u,3u}) *quad++=std::uint16_t(4*i+k);
    }
    sheet->Unlock();
    return true;
}

void TrailBuffer::ResetIndices() { defaultIndices.reset(); }

bool TrailBuffer::Initialize(ID3DVertexFormat* format) {
    auto* resources=ParticleServices::Resources();
    if (!resources || !format) return false;
    auto* sheet=resources->CreateVertexSheet(1,4*Capacity,format);
    if (sheet!=mVertices.get()) mVertices.reset(sheet);
    auto& trailIndices=ParticleServices::Trail(defaultIndices);
    if (!trailIndices && !CreateIndices(*resources)) return false;
    return sheet!=nullptr;
}

TrailBuffer::Vertex* TrailBuffer::Lock(std::uint32_t count) {
    auto* stream=mVertices ? mVertices->GetStream(0) : nullptr;
    mMapped=stream ? static_cast<Vertex*>(stream->Lock(0,4*count,false,true)) : nullptr;
    return mMapped;
}

TrailBuffer::Vertex* TrailBuffer::Lock(std::uint32_t first,std::uint32_t count) {
    auto* stream=mVertices ? mVertices->GetStream(0) : nullptr;
    mMapped=stream ? static_cast<Vertex*>(stream->Lock(4*first,4*count,true,false)) : nullptr;
    return mMapped;
}

void TrailBuffer::Unlock() {
    if (mMapped) {
        mVertices->GetStream(0)->Unlock();
        mMapped=nullptr;
    }
}

void TrailBuffer::Draw(std::uint32_t first,std::uint32_t count) {
    auto& trailIndices=ParticleServices::Trail(defaultIndices);
    if (!count || count>MaxQuads || !mVertices || !trailIndices) return;
    auto& device=CD3DDevice::Get();
    auto* renderer=device.GetRenderer();
    if (!renderer) return;
    device.Bind(*mVertices,*trailIndices);
    renderer->DrawIndexed({4,4*count,6*count,6*(MaxQuads-count),std::int32_t(4*first)});
    ParticleServices::Submit(&SceneEffectCounts::trailQuads,count);
    device.Unbind();
}

bool ParticleTimes::Advance(float time) {
    while (mFirst<mTimes.size()) {
        auto& t=mTimes[mFirst];
        if (t.lifetime+t.start>time) return false;
        ++mFirst;
    }
    return true;
}

ParticlePage::ParticlePage(ParticleBuffer& b) : mBuffer(b) {
    mTimes.reserve(b.Capacity());
    mPacked.reserve(b.Capacity());
}

void ParticlePage::Upload(float time,const std::vector<SWorldParticle>& pending,std::size_t& next) {
    if (next>=pending.size() || Written()>=mBuffer.Capacity()) return;
    auto count=std::uint32_t(std::min<std::size_t>(pending.size()-next,mBuffer.Capacity()-Written()));
    auto* dest=Written() ? mBuffer.Lock(Written(),count) : mBuffer.Lock(count);
    if (!dest) {
        mPacked.clear();
        Reset();
        next=pending.size();
        return;
    }
    for (std::uint32_t i=0;i<count;++i) {
        auto& p=pending[next+i];
        float start=p.startTime+time;
        mTimes.push_back({start,p.lifetime});
        mPacked.push_back(Pack(p,start));
        dest[i]=mPacked.back();
    }
    mBuffer.Unlock();
    next+=count;
}

bool ParticlePage::Restore() const {
    if (!Written()) return true;
    if (mPacked.size()!=Written()) return false;
    auto* output=mBuffer.Lock(Written());
    if (!output) return false;
    std::copy(mPacked.begin(),mPacked.end(),output);
    mBuffer.Unlock();
    return true;
}

void ParticlePage::Draw() const {
    mBuffer.Draw(int(First()),int(Written()-First()));
}

WorldTrail CopyTrail(const WorldTrail& in) {
    WorldTrail out;
    for (int i=0;i<2;++i) {
        out.position[i]=Load(in.position[i]);
        out.direction[i]=Load(in.direction[i]);
        out.startTime[i]=LoadX87(in.startTime[i]);
        out.parameters[i]=LoadX87(in.parameters[i]);
        out.textures[i]=in.textures[i];
    }
    out.lifetime=LoadX87(in.lifetime);
    out.time=LoadX87(in.time);
    out.order=LoadX87(in.order);
    out.parameter=LoadX87(in.parameter);
    out.blend=in.blend;
    return out;
}

void TrailPage::Upload(float time,std::vector<WorldTrail>& pending) {
    auto count=std::uint32_t(std::min<std::size_t>(pending.size(),TrailBuffer::Capacity-Written()));
    if (!count) return;
    auto* dest=Written() ? mBuffer.Lock(Written(),count) : mBuffer.Lock(count);
    if (!dest) {
        mPacked.clear();
        Reset();
        pending.clear();
        return;
    }
    for (std::uint32_t i=0;i<count;++i) {
        auto& t=pending[i];
        float start=t.startTime[1]>t.startTime[0] ? t.startTime[1] : t.startTime[0];
        mTimes.push_back({start+time,t.lifetime+2.0f});
        t.startTime[0]=time+t.startTime[0]+1.0f;
        t.startTime[1]=t.startTime[1]+time+1.0f;
        t.time=t.time+time+1.0f;
        mPacked.push_back(Pack(t,0,true));
        mPacked.push_back(Pack(t,1,true));
        mPacked.push_back(Pack(t,1,false));
        mPacked.push_back(Pack(t,0,false));
        dest=std::copy(mPacked.end()-4,mPacked.end(),dest);
    }
    // The x86 erase shifts the remaining records through the x87 copy path.
    for (std::size_t i=count;i<pending.size();++i)
        pending[i-count]=CopyTrail(pending[i]);                                 // 0x4cc810
    pending.resize(pending.size()-count);
    mBuffer.Unlock();
}

bool TrailPage::Restore() const {
    if (!Written()) return true;
    if (mPacked.size()!=4*Written()) return false;
    auto* output=mBuffer.Lock(Written());
    if (!output) return false;
    std::copy(mPacked.begin(),mPacked.end(),output);
    mBuffer.Unlock();
    return true;
}

void TrailPage::Draw() const {
    mBuffer.Draw(First(),Written()-First());
}

} // namespace Moho
