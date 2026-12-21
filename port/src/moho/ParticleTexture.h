#pragma once
#include "CountedObject.h"
#include "D3DResources.h"
#include "ThreadSafeCountedObject.h"
#include <string>

namespace Moho {

class CParticleTexture : public ThreadSafeCountedObject {
public:
    explicit CParticleTexture(const char* name) : mName(name) {}                 // 0x4bb340
    const std::string& GetName() const { return mName; }                         // 0x4bb3c0
    ~CParticleTexture() override=default;                                       // 0x4bb3d0, 0x4bb3f0

    // A missing map is represented by a null counted pointer.
    static std::shared_ptr<ID3DTextureSheet> Resolve(CParticleTexture*);         // 0x4bb5c0

private:
    std::string mName;
    std::shared_ptr<ID3DTextureSheet> mSheet;
};

using ParticleTexturePtr=CountedPtr<CParticleTexture>;
void PARTICLETEXTURE_RegisterReflection();

} // namespace Moho
