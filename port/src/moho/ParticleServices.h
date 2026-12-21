#pragma once
#include "D3DDevice.h"
#include "QuadBuffers.h"

namespace Moho {

struct SceneEffectCounts {
    // Totals since construction, independent of the number of display heads.
    std::uint64_t particles=0,trails=0,beams=0;
    // Hardware submissions include each rendered view.
    std::uint64_t particleQuads=0,trailQuads=0,beamQuads=0,draws=0,refractions=0;
};

struct ParticleDeviceBuffers {
    QuadBuffers quads;
    std::unique_ptr<ID3DIndexSheet> trail;
};

// A view can supply its own shader library and resource pool on the render
// thread. Outside that call the device continues to supply both services.
class ParticleServices {
    inline static thread_local ParticleServices* current=nullptr;
    ParticleServices* previous=current;
    D3DShaderLibrary& library;
    D3DDeviceServices& resources;
    CD3DDevice* savedDevice;
    SceneEffectCounts& counts;
    ParticleDeviceBuffers& buffers;
public:
    ParticleServices(D3DShaderLibrary& l,D3DDeviceServices& pool,SceneEffectCounts& totals,
                     ParticleDeviceBuffers& geometry)
        : library(l),resources(pool),savedDevice(pool.mDevice),counts(totals),buffers(geometry) {
        pool.mDevice=&CD3DDevice::Get();
        current=this;
    }
    ~ParticleServices() {
        current=previous;
        resources.mDevice=savedDevice;
    }
    ParticleServices(const ParticleServices&)=delete;
    ParticleServices& operator=(const ParticleServices&)=delete;
    static D3DShaderLibrary* Shaders() {
        return current ? &current->library : CD3DDevice::Get().GetShaders();
    }
    static D3DDeviceServices* Resources() {
        return current ? &current->resources : CD3DDevice::Get().GetResources();
    }
    static QuadBuffers& Quads() {
        return current ? current->buffers.quads : QuadBuffers::Get();
    }
    static std::unique_ptr<ID3DIndexSheet>& Trail(std::unique_ptr<ID3DIndexSheet>& fallback) {
        return current ? current->buffers.trail : fallback;
    }
    static void Submit(std::uint64_t SceneEffectCounts::* field,unsigned quads) {
        if (!current) return;
        current->counts.*field+=quads;
        ++current->counts.draws;
    }
};
} // namespace Moho
