#pragma once
#include "WorldParticle.h"
#include "ShaderBindings.h"
#include <array>

namespace Moho {

// Trail records travel through the draw queue as 0x5c-byte records on x86.
struct WorldTrail {
    gpg::Vector3 position[2]{},direction[2]{};
    float startTime[2]{},lifetime=0,time=0;
    float parameters[2]{},order=0,parameter=0;
    ParticleTexturePtr textures[2];
    SWorldBeam::BlendMode blend{};
};

template<std::size_t N> using ParticleSheets=std::array<std::shared_ptr<ID3DTextureSheet>,N>;

struct BeamProgram {
    ParticleSheets<2> textures;
    SWorldBeam::BlendMode blend{};
    int program=-1;
    std::array<ShaderBinding,2> bindings{};

    BeamProgram()=default;
    explicit BeamProgram(const SWorldBeam&);
    bool operator<(const BeamProgram&) const;                                    // 0x4bd8d0
    bool Ready() const;                                                         // 0x4bd910
    void Compile(ShaderBindings&);                                               // 0x4bd940
};

struct ParticleKey {
    float order=0;
    bool drag=false,distortion=false;
    ParticleSheets<3> textures;
    int features=0;
    SWorldParticle::BlendMode blend{};
    SWorldParticle::ZMode depth{};

    ParticleKey()=default;
    explicit ParticleKey(const SWorldParticle&);
    ParticleKey(const ParticleKey& b) { *this=b; }                               // 0x4c29e0
    ParticleKey& operator=(const ParticleKey&);                                   // 0x4c2a80
    bool operator<(const ParticleKey&) const;                                    // 0x4bedc0
    bool operator==(const ParticleKey&) const;                                   // 0x4bee60
};

struct TrailKey {
    float order=0;
    ParticleSheets<2> textures;
    SWorldBeam::BlendMode blend{};

    TrailKey()=default;
    explicit TrailKey(const WorldTrail&);                                        // 0x4beed0
    TrailKey(const TrailKey& b) { *this=b; }                                     // 0x4c2d50
    TrailKey& operator=(const TrailKey&);                                         // 0x4c2dc0
    bool operator<(const TrailKey&) const;                                       // 0x4bf020
    bool operator==(const TrailKey&) const;                                      // 0x4bf080
};

struct ParticleProgram {
    ParticleKey key;
    int program=-1;
    std::array<ShaderBinding,4> bindings{};

    ParticleProgram(ShaderBindings&,const SWorldParticle&);                      // 0x4c01b0
    bool Ready() const;                                                         // 0x4bfe20
};

struct TrailProgram {
    TrailKey key;
    int program=-1;
    std::array<ShaderBinding,2> bindings{};

    TrailProgram(ShaderBindings&,const WorldTrail&);                             // 0x4c1a80
    bool Ready() const;                                                         // 0x4c25eb
};

} // namespace Moho
