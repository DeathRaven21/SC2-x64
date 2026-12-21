#include "ParticleBuffer.h"
#include "ParticleServices.h"
#include <algorithm>
#include <cstring>

namespace Moho {
namespace gal=gpg::gal;

ParticleBuffer::~ParticleBuffer() { Reset(); }

void ParticleBuffer::Reset() {
    mFormat.reset();                                                            // 0x4bb2b0
    mQuad.reset();
    mInstances.reset();
    mIndices.reset();
    mReady=false;
}

ParticleBuffer::Instance* ParticleBuffer::Lock(std::uint32_t count) {
    if (!Create()) return nullptr;
    return static_cast<Instance*>(mInstances->Lock(0,count*Stride,gal::VertexBuffer::Discard));
}

ParticleBuffer::Instance* ParticleBuffer::Lock(std::uint32_t first,std::uint32_t count) {
    if (!Create()) return nullptr;
    return static_cast<Instance*>(mInstances->Lock(first*Stride,count*Stride,gal::VertexBuffer::NoOverwrite));
}

void ParticleBuffer::Unlock() {
    if (Create()) mInstances->Unlock();
}

void ParticleBuffer::Draw(int first,int count) {
    if (count<=0 || !Create()) return;
    auto* renderer=CD3DDevice::Get().GetRenderer();
    if (!renderer) return;
    int available=int(mCapacity-std::uint32_t(first));
    auto frequency=std::uint32_t(std::max(0,std::min(count,available)));
    renderer->SetLayout(mFormat);
    renderer->SetVertexBuffer(0,mQuad,frequency,0);
    renderer->SetVertexBuffer(1,mInstances,1,std::uint32_t(first));
    renderer->SetIndexBuffer(mIndices);
    renderer->DrawIndexed(gal::DrawIndexedContext(4,4,6,0,0));
    ParticleServices::Submit(&SceneEffectCounts::particleQuads,frequency);
}

bool ParticleBuffer::Create() {
    if (mReady) return true;
    auto* device=gal::Device::GetInstance();
    if (!device) return false;
    auto fail=[this]() { Reset(); return false; };
    mFormat=device->GetVertexFormat(9);
    mQuad=device->CreateVertexBuffer({2,4,8,1});
    if (!mQuad) return fail();
    void* p=mQuad->Lock(0,0,0);
    if (!p) return fail();
    constexpr float quad[]={-1,-1, 1,-1, 1,1, -1,1};                           // 0x133f720
    std::memcpy(p,quad,sizeof quad);
    mQuad->Unlock();

    mInstances=device->CreateVertexBuffer({3,mCapacity,Stride,2});
    mIndices=device->CreateIndexBuffer(gal::IndexBufferContext(6));
    if (!mInstances || !mIndices) return fail();
    p=mIndices->Lock(0,0,0);
    if (!p) return fail();
    constexpr std::uint16_t indices[]={0,1,2,0,2,3};                          // 0x133f29c
    std::memcpy(p,indices,sizeof indices);
    mIndices->Unlock();
    mReady=true;
    return true;
}

} // namespace Moho
