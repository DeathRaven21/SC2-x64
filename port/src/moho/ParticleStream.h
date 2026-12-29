#pragma once
#include "ParticleBuffer.h"
#include "ParticlePrograms.h"
#include <vector>

namespace Moho {

class TrailBuffer {
public:
    struct Vertex {
        gpg::Vector3 position,direction;
        float start,lifetime,parameter,scale,u,v,time;
    };
    static_assert(sizeof(Vertex)==0x34);
    static constexpr std::uint32_t MaxQuads=16384;
    static constexpr std::uint32_t Capacity=100;

    TrailBuffer()=default;                                                       // 0x4c4570
    bool Initialize(ID3DVertexFormat*);                                         // 0x4c45a0
    Vertex* Lock(std::uint32_t count);                                          // 0x4c4630
    Vertex* Lock(std::uint32_t first,std::uint32_t count);                      // 0x4c4660
    void Unlock();                                                              // 0x4c4690
    void Draw(std::uint32_t first,std::uint32_t count);                        // 0x4c46c0
    static void ResetIndices();                                                // 0x109acb0
private:
    static bool CreateIndices(ID3DDeviceResources&);                            // 0x4c68e0
    std::unique_ptr<ID3DVertexSheet> mVertices;
    Vertex* mMapped=nullptr;
};

struct ParticleLifetime { float start,lifetime; };

// A page is append-only. Expiration advances the first visible record without
// reclaiming the old space until the whole page goes back to the buffer pool.
class ParticleTimes {
    std::uint32_t mFirst=0;
protected:
    std::vector<ParticleLifetime> mTimes;
    bool Advance(float time);
    void Reset() { mTimes.clear(); mFirst=0; }
public:
    std::uint32_t First() const { return mFirst; }
    std::uint32_t Written() const { return std::uint32_t(mTimes.size()); }
    const auto& Times() const { return mTimes; }
};

class ParticlePage : public ParticleTimes {
    ParticleBuffer& mBuffer;
    // Active pages keep their upload data across a device reset.
    std::vector<ParticleBuffer::Instance> mPacked;
public:
    explicit ParticlePage(ParticleBuffer&);                                     // 0x4bfe60
    ParticleBuffer& Buffer() const { return mBuffer; }
    bool Expired(int time) { return Advance(float(time)); }                     // 0x4bfec0
    void Upload(float time,const std::vector<SWorldParticle>&,std::size_t&);    // 0x4bff10
    bool Restore() const;
    void Draw() const;                                                         // 0x4c0190
};

class TrailPage : public ParticleTimes {
    TrailBuffer& mBuffer;
    std::vector<TrailBuffer::Vertex> mPacked;
public:
    explicit TrailPage(TrailBuffer& b) : mBuffer(b) {}                           // 0x4c16a0
    TrailBuffer& Buffer() const { return mBuffer; }
    bool Expired(float time) { return Advance(time); }                           // 0x4c16c0
    void Upload(float time,std::vector<WorldTrail>&);                           // 0x4c16f0
    bool Restore() const;
    void Draw() const;                                                         // 0x4c1a60
};

WorldTrail CopyTrail(const WorldTrail&);                                        // 0x4c9cc0

} // namespace Moho
