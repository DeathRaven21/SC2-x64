// Resource interfaces used by the Moho device and texture consumers.
#pragma once
#include "gpg/Geometry.h"
#include "gpg/GraphicsDevice.h"
#include "gpg/Rect.h"
#include <utility>

namespace gpg { class Stream; }

namespace Moho {

class ResourceWatcher;

struct ID3DTextureSheet {
    virtual ~ID3DTextureSheet() = default;
    virtual gpg::Vector3 GetSize() const = 0;                                     // +0x04
    virtual std::pair<uint32_t,uint32_t> GetDimensions() const { return {}; }     // +0x08
    virtual uint32_t GetOption50() const { return 0; }                            // +0x0c
    virtual bool IsReady() const { return true; }                                 // +0x10
    virtual std::shared_ptr<gpg::gal::Texture> GetTexture() const = 0;            // +0x14
    virtual bool Lock(uint32_t&, void*&) { return false; }                       // +0x18
    virtual bool LockRegion(const gpg::Rect2i&, uint32_t&, void*&) {
        return false;                                                             // +0x1c
    }
    virtual bool Unlock() { return false; }                                      // +0x20
    virtual bool Read(gpg::Stream&) { return false; }                            // +0x24
    virtual bool Write(gpg::Stream&, bool) { return false; }                     // +0x28
};
struct ID3DRenderTarget {
    virtual ~ID3DRenderTarget() = default;
    virtual std::shared_ptr<gpg::gal::RenderTarget> GetTarget() const = 0;        // +0x08
};
struct ID3DDepthStencil {
    virtual ~ID3DDepthStencil() = default;
    virtual std::shared_ptr<gpg::gal::DepthStencilTarget> GetDepth() const = 0;   // +0x08
};

struct ID3DVertexFormat {
    virtual ~ID3DVertexFormat() = default;
    virtual uint32_t GetStreamCount() const = 0;                                 // +0x00
    virtual uint32_t GetStride(uint32_t stream) const = 0;                       // +0x04
    virtual void Bind() = 0;                                                     // +0x08
};
struct ID3DVertexStream {
    virtual ~ID3DVertexStream() = default;
    virtual std::shared_ptr<gpg::gal::VertexBuffer> GetBuffer() const = 0;        // +0x04
    virtual void* Lock(uint32_t first, uint32_t count, bool noOverwrite = false,
                       bool discard = false) = 0;                                // +0x08
    virtual void Unlock() = 0;                                                   // +0x0c
};
struct ID3DVertexSheet {
    virtual ~ID3DVertexSheet() = default;
    virtual void Release() { delete this; }                                      // +0x04
    virtual ID3DVertexStream* GetStream(uint32_t = 0) const { return nullptr; }   // +0x20
    virtual uint32_t GetCount() const = 0;                                       // +0x14
    virtual void Bind() = 0;                                                     // +0x24
    virtual void Unbind() = 0;                                                   // +0x28
};
struct ID3DIndexSheet {
    virtual ~ID3DIndexSheet() = default;
    virtual void Release() { delete this; }                                      // +0x04
    virtual void* Lock(uint32_t, uint32_t, bool = false, bool = false) {
        return nullptr;                                                          // +0x1c
    }
    virtual void Unlock() {}                                                     // +0x20
    virtual uint32_t GetCount() const = 0;
    virtual void Bind() = 0;
    virtual void Unbind() = 0;
};
struct VertexRange {
    ID3DVertexSheet* sheet;
    int32_t base;
    uint32_t first, last;
    uint32_t Count() const { return last - first + 1; }
};
struct IndexRange {
    ID3DIndexSheet* sheet;
    uint32_t first, count;
};

struct DeferredResource;
struct ID3DDeviceResources {
    virtual ~ID3DDeviceResources() = default;
    virtual void SetSkipLevels(uint32_t) {}                                      // +0x00
    virtual uint32_t GetSkipLevels() const { return 0; }                          // +0x04
    virtual ID3DVertexFormat* GetVertexFormat(uint32_t) { return nullptr; }       // +0x14
    virtual ID3DVertexSheet* CreateVertexSheet(uint32_t, uint32_t,
                                               ID3DVertexFormat*) { return nullptr; } // +0x18
    virtual ID3DIndexSheet* CreateIndexSheet(uint32_t, uint32_t) { return nullptr; } // +0x1c
    virtual ID3DVertexStream* CreateVertexStream(uint32_t, uint32_t, uint32_t,
                                                ID3DVertexFormat*) { return nullptr; } // +0x20
    virtual ID3DVertexSheet* CreateVertexSheet(uint32_t, uint32_t, ID3DVertexFormat*,
                                               ID3DVertexStream* const*) { return nullptr; } // +0x24
    virtual std::shared_ptr<ID3DTextureSheet> LoadTexture(const char* path,
                                                        ResourceWatcher* watcher, bool fallback) = 0; // +0x28
    virtual std::shared_ptr<ID3DTextureSheet> CreateTexture(
        uint32_t, uint32_t, uint32_t, bool = false) { return {}; }                // +0x44, +0x48
    virtual void DumpPreloadedTextures(gpg::Stream&) {}                          // +0x5c

    // The original slot offsets below identify call sites in the x86 executable.
    virtual std::shared_ptr<ID3DRenderTarget> CreateRenderTarget(
        uint32_t, uint32_t, uint32_t) { return {}; }                             // +0x08
    virtual std::shared_ptr<ID3DRenderTarget> CreateRenderTarget(
        const gpg::gal::RenderTargetContext&) { return {}; }                    // +0x0c
    virtual std::shared_ptr<ID3DDepthStencil> CreateDepthStencil(
        uint32_t, uint32_t, uint32_t) { return {}; }                             // +0x10
    virtual std::shared_ptr<ID3DTextureSheet> LoadDeferredTexture(
        const char*, ResourceWatcher*, bool) { return {}; }                             // +0x2c
    virtual std::shared_ptr<ID3DTextureSheet> LoadCachedTexture(
        const char*, ResourceWatcher*, bool) { return {}; }                             // +0x30
    virtual std::shared_ptr<DeferredResource> RequestTexture(const char*) {
        return {};                                                              // +0x34
    }
    virtual std::shared_ptr<ID3DTextureSheet> LoadUncachedTexture(const char*) {
        return {};                                                              // +0x38
    }
    virtual std::shared_ptr<ID3DTextureSheet> LoadTextureBytes(
        const char*, const void*, std::size_t) { return {}; }                   // +0x3c
    virtual std::shared_ptr<ID3DTextureSheet> CreateDynamicTexture(
        uint32_t, uint32_t, uint32_t) { return {}; }                             // +0x40
    virtual std::shared_ptr<ID3DTextureSheet> CreateTextureWithUsage(
        uint32_t, uint32_t, uint32_t, uint32_t, bool) { return {}; }            // +0x4c
    virtual void UpdateTexture(std::shared_ptr<ID3DTextureSheet>,
                               std::shared_ptr<ID3DTextureSheet>) {}            // +0x50
    // 0x446d70 ignores the leading words and releases the last argument on return.
    virtual bool Slot54(uintptr_t, uintptr_t, std::shared_ptr<void>) {
        return true;                                                            // +0x54
    }
    virtual std::shared_ptr<ID3DTextureSheet> Readback(
        ID3DRenderTarget&, std::shared_ptr<ID3DTextureSheet>) { return {}; }    // +0x58
};

} // namespace Moho
