#pragma once
#include "D3DResources.h"
#include "ShaderBindings.h"
#include "gpg/DListNode.h"

namespace Moho {

class CD3DDevice;
class CommandLine;
struct WindowRect;

struct SD3DDeviceEvent {
    enum Type : uint32_t { Created, Lost };
    Type type;
    bool initialOrFinal;
};

struct D3DDeviceListener : gpg::DListNode {
    D3DDeviceListener() = default;
    D3DDeviceListener(const D3DDeviceListener&) = delete;
    D3DDeviceListener& operator=(const D3DDeviceListener&) = delete;
    virtual ~D3DDeviceListener() { Unlink(); }
    virtual void OnDeviceEvent(const SD3DDeviceEvent&) = 0;
};

// The game client is borrowed until shutdown.
struct ID3DDeviceClient {
    virtual ~ID3DDeviceClient() = default;
    virtual void Refresh(bool erase, const WindowRect*) = 0;                     // +0xf0
    virtual void OnDeviceCreated(bool initial) = 0;                             // +0x20c
    virtual void Render() = 0;                                                   // +0x210
    virtual void OnDeviceLost(bool final) = 0;                                  // +0x218
};

// Host interfaces for the shader library and CD3DDeviceResources pool.
// Construction and destruction of the concrete pool belong to 0x444fb0
// and 0x445280. The owner installs the pool before initializing the device.
struct D3DShaderLibrary : ShaderBindings {
    virtual ~D3DShaderLibrary() = default;                                       // 0x460510
    virtual void Recompile() {}                                                 // 0x4611b0
    virtual void Load() = 0;                                                     // 0x461de0
    virtual void SetAnisotropicFiltering(unsigned level) = 0;                    // 0x461c20
    virtual void SetTime(float) {}                                               // 0x45f4c0
};
struct D3DDeviceServices : ID3DDeviceResources {
    CD3DDevice* mDevice = nullptr;
    virtual void RestoreResources(bool initial) = 0;                             // 0x445390
    virtual void LoseResources() = 0;                                            // 0x4454d0
    virtual void ShutdownResources() = 0;                                        // 0x4456f0
    virtual void ResetCache() = 0;                                               // 0x4bf7c0
    virtual std::unique_ptr<D3DShaderLibrary> CreateShaders(const char* path) = 0; // 0x45fd90
    // +0x44 (0x446930) or +0x48 (0x446a70) when alternate is true.
    std::shared_ptr<ID3DTextureSheet> CreateTexture(
        uint32_t width, uint32_t height, uint32_t format, bool alternate = false) override = 0;
    virtual void RestoreWindow(void* window);                                    // ShowWindow, SW_RESTORE
};

} // namespace Moho
