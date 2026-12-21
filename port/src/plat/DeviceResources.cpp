#include "gpg/DeviceResources.h"
#include <windows.h>
#include <d3d9.h>

namespace gpg::gal {

// Extract under the mutex, then invoke driver code without holding the lock.
template<class T, class F>
static void Consume(std::list<T>& queue, std::mutex& mutex, F release) {
    std::list<T> batch;
    {
        std::lock_guard<std::mutex> guard(mutex);
        batch.splice(batch.end(),queue);
    }
    while (!batch.empty()) {
        release(batch.front());
        batch.pop_front();
    }
}

void DeviceResources9::DrainTextures() { // 0xbaba90, 0xbabc30
    if (OnDeviceThread())
        Consume(textures_,mutex_,[](DeferredTexture& t) { t.texture->Release(); });
}
void DeviceResources9::DrainIndices() { // 0xba86f0
    if (OnDeviceThread())
        Consume(indices_,mutex_,[](auto* i) { i->Release(); });
}
void DeviceResources9::DrainVertices() { // 0xbac900
    if (OnDeviceThread())
        Consume(vertices_,mutex_,[](auto* v) { v->Release(); });
}
void DeviceResources9::Drain() {
    DrainTextures();
    DrainIndices();
    DrainVertices();
}
DeviceResources9::~DeviceResources9() {
    // Normal shutdown drains on the owner thread before releasing the device.
    // Free any outstanding references even if the last holder outlives it.
    for (auto& t : textures_) t.texture->Release();
    for (auto* i : indices_) i->Release();
    for (auto* v : vertices_) v->Release();
}

void DeviceResources9::Release(IDirect3DBaseTexture9* t, const TextureContext& c) {
    if (!t) return;
    if (OnDeviceThread()) {
        DrainTextures();
        t->Release();
    } else {
        std::lock_guard<std::mutex> guard(mutex_);
        textures_.push_back({t,c}); // 0xbabba0
    }
}
void DeviceResources9::Release(IDirect3DIndexBuffer9* i) {
    if (!i) return;
    if (OnDeviceThread()) {
        DrainIndices();
        i->Release();
    } else {
        std::lock_guard<std::mutex> guard(mutex_);
        indices_.push_back(i); // 0xba8ab0
    }
}
void DeviceResources9::Release(IDirect3DVertexBuffer9* v) {
    if (!v) return;
    if (OnDeviceThread()) {
        DrainVertices();
        v->Release();
    } else {
        std::lock_guard<std::mutex> guard(mutex_);
        vertices_.push_back(v); // 0xbaccc0
    }
}

DeviceStatus DeviceResources9::Test(IDirect3DDevice9* device) { // 0xb9d1a0
    Drain();
    HRESULT hr = device->TestCooperativeLevel();
    if (hr == D3DERR_DEVICENOTRESET) return DeviceStatus::NeedsReset;
    return hr == S_OK ? DeviceStatus::Ready : DeviceStatus::Lost;
}

} // namespace gpg::gal
