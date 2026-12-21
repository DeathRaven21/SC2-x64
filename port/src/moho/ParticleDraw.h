#pragma once
#include "BeamGeometry.h"
#include "ParticlePrograms.h"
#include <map>

namespace gpg::gal { class Renderer; }

namespace Moho {

// Both particle passes and the beam pass use the same stage binding order.
void Activate(ShaderBindings&,gpg::gal::Renderer&,const ParticleProgram&);        // 0x4c11d0
void Activate(ShaderBindings&,gpg::gal::Renderer&,const TrailProgram&);           // 0x4c23e0
void BindRefraction(ShaderBindings&,gpg::gal::Renderer&,const ParticleProgram&,
                    ID3DRenderTarget*);                                         // 0x4c1460

class BeamQueue {
    std::unique_ptr<ID3DVertexSheet> mVertices;
    ID3DVertexFormat* mFormat=nullptr;
    std::map<BeamProgram,std::vector<SWorldBeam>> mGroups;
public:
    BeamQueue()=default;                                                        // 0x4bddc0
    ~BeamQueue()=default;                                                       // 0x4bfd70
    void Add(const SWorldBeam&);                                                // 0x4bde60
    void Clear() { mGroups.clear(); }                                            // 0x4bde30
    void Draw(float time);                                                      // 0x4be830
    const auto& Groups() const { return mGroups; }
};

} // namespace Moho
