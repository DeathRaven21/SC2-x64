#pragma once
#include "DrawMath.h"
#include "ResourceFactory.h"
#include "gpg/MemBuffer.h"
#include <cstdint>
#include <string>

namespace Moho {

struct ScaHeader {
    std::uint32_t signature,version,frames;
    float duration;
    std::uint32_t bones,nameOffset,linkOffset,dataOffset,frameSize;
};

struct ScaTransform {
    gpg::Vector3 position;
    draw::Rotation rotation;
};

// Version > 100 stores independent arrays of timed keys for each bone.
// The rotation precedes position here, unlike the root and dense frames.
struct ScaKey {
    float time;
    draw::Rotation rotation;
    gpg::Vector3 position;
};
static_assert(sizeof(ScaHeader)==36 && sizeof(ScaTransform)==28 && sizeof(ScaKey)==32);

class RScaResource {
public:
    bool Load(const char* name,gpg::MemBuffer<char> data);                     // 0x5d9e90
    const ScaHeader& Header() const { return mHeader; }
    const gpg::MemBuffer<char>& Bytes() const { return mBytes; }
    const char* BoneName(unsigned index) const;
    int Parent(unsigned index) const;
    ScaTransform Root() const;
    bool DenseBone(unsigned frame,unsigned bone,ScaTransform& result) const;
    bool HasValidTracks() const { return mValidTracks; }
    bool FindKeys(int bone,float time,ScaKey& before,ScaKey& after) const;      // 0x5da180

    std::string mName;

private:
    const char* Track(unsigned index,unsigned& count) const;
    gpg::MemBuffer<char> mBytes;
    ScaHeader mHeader{};
    bool mValidTracks=false;
};

using AnimationFileReader=gpg::MemBuffer<char> (*)(const char*);
class CScaResourceFactory final : public ResourceFactory<RScaResource> {
public:
    explicit CScaResourceFactory(ResourceFactoryHost* host=nullptr,AnimationFileReader read=nullptr)
        : ResourceFactory(host),mRead(read) {}
    std::shared_ptr<RScaResource> Load(const char*) override;                  // 0x5da4e0
private:
    AnimationFileReader mRead;
};

std::shared_ptr<RScaResource> GetScaResource(ResourceFactoryHost&,const char*); // 0x5dabf0
void SCA_RegisterReflection();
} // namespace Moho
