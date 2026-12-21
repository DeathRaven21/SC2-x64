#pragma once
#include "GraphicsContext.h"
#include <list>
#include <mutex>
#include <thread>

struct IDirect3DDevice9;
struct IDirect3DBaseTexture9;
struct IDirect3DIndexBuffer9;
struct IDirect3DVertexBuffer9;

namespace gpg::gal {
enum class DeviceStatus : uint8_t { Ready, NeedsReset, Lost };

// One queue set per active D3D9 renderer. Only its creating thread drains
// these lists. Retain the texture metadata until the driver receives Release.
class DeviceResources9 {
    struct DeferredTexture {
        IDirect3DBaseTexture9* texture;
        TextureContext context;
    };
    const std::thread::id owner_ = std::this_thread::get_id();
    std::mutex mutex_;
    std::list<DeferredTexture> textures_;
    std::list<IDirect3DIndexBuffer9*> indices_;
    std::list<IDirect3DVertexBuffer9*> vertices_;
public:
    // Ex does not support D3DPOOL_MANAGED. The pool policy follows the
    // creating device, including while an old queue is being drained.
    const bool extended;
    explicit DeviceResources9(bool ex=false):extended(ex) {}
    bool OnDeviceThread() const { return owner_ == std::this_thread::get_id(); }
    void Release(IDirect3DBaseTexture9*, const TextureContext&);
    void Release(IDirect3DIndexBuffer9*);
    void Release(IDirect3DVertexBuffer9*);
    void DrainTextures();
    void DrainIndices();
    void DrainVertices();
    void Drain();
    ~DeviceResources9();
    DeviceStatus Test(IDirect3DDevice9*);
};

inline DeviceStatus TestDevice10() { return DeviceStatus::Ready; } // 0xbb1e80

} // namespace gpg::gal
