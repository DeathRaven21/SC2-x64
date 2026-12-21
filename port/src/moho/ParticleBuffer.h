#pragma once
#include "gpg/GraphicsBuffer.h"
#include "gpg/VertexFormat.h"
#include <cstdint>
#include <memory>

namespace Moho {

class ParticleBuffer {
public:
    // Stream 1 of GAL layout 9 advances once per particle.
    struct Instance { float values[29]; };
    static constexpr std::uint32_t Stride=sizeof(Instance);
    static_assert(Stride==0x74);

    explicit ParticleBuffer(std::uint32_t capacity) : mCapacity(capacity) {}     // 0x4babd0
    ParticleBuffer(const ParticleBuffer&)=delete;
    ParticleBuffer& operator=(const ParticleBuffer&)=delete;
    virtual ~ParticleBuffer();                                                  // 0x4bac00, 0x4bac20

    void Reset();                                                               // 0x4bad40
    std::uint32_t Capacity() const { return mCapacity; }                         // 0x4bad70
    Instance* Lock(std::uint32_t count);                                        // 0x4bad80
    Instance* Lock(std::uint32_t first,std::uint32_t count);                    // 0x4badb0
    void Unlock();                                                              // 0x4badf0
    void Draw(int first,int count);                                             // 0x4bae10
    bool Create();                                                              // 0x4baf90

private:
    std::uint32_t mCapacity;
    std::shared_ptr<gpg::gal::VertexFormat> mFormat;
    std::shared_ptr<gpg::gal::VertexBuffer> mQuad,mInstances;
    std::shared_ptr<gpg::gal::IndexBuffer> mIndices;
    bool mReady=false;
};

} // namespace Moho
