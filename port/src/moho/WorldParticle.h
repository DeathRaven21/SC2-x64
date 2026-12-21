#pragma once
#include "ParticleTexture.h"
#include "TransformReflect.h"

namespace Moho {

// The original SWorldBeam occupies 0xcc bytes. Only the pointers expand on
// x64. The endpoint poses hold the previous and current simulation samples.
struct SWorldBeam {
    enum class BlendMode : int {};
    VTransform start[2]{},end[2]{};
    float rate=0;
    gpg::Vector3 offset[2]{};
    float width=0;
    Vector4f color[2]{};
    ParticleTexturePtr textures[2];
    float textureParameters[2]{};
    float textureRepeat=0;      // x86 +0xc0, used by the draw path only
    BlendMode blend{};
    bool separateEnd=false;
};

// The scalar groups are kept in memory order. The archive moves the two
// flags to the front and writes the +0x58 group after the render state.
struct SWorldParticle {
    enum class BlendMode : int {};
    enum class ZMode : int {};
    float scale=0;
    gpg::Vector3 position{},velocity{},acceleration{};
    float startTime=0,lifetime=0;
    float parameters[10]{};
    float extra[6]{};
    ParticleTexturePtr textures[3];
    int first=0,second=0;
    BlendMode blend{};
    ZMode z{};
    bool flags[2]{};
};

void WORLDPARTICLE_RegisterReflection();

} // namespace Moho
