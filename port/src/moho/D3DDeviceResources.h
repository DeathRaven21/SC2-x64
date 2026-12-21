#pragma once
#include "D3DDeviceHost.h"
#include "D3DSheets.h"
#include "D3DTargets.h"
#include "D3DTextureResource.h"
#include "D3DTextureSheet.h"
#include "DiskWatchListener.h"
#include <functional>

namespace Moho {

// Borrowed host services used outside the resource pool. The resource
// manager must outlive its registered factories.
struct D3DResourceCalls {
    CDiskWatchHost* watch = nullptr;
    ResourceFactoryHost* resources = nullptr;
    TextureFileReader read;
    std::function<std::string(const char*)> toVirtual;
    std::function<void()> resetCache;                                           // 0x4bf7c0
    std::function<std::unique_ptr<D3DShaderLibrary>(const char*)> shaders;      // 0x45fd90
};

class CD3DDeviceResources final : public D3DDeviceServices, public CDiskWatchListener {
    using Texture = std::shared_ptr<ID3DTextureSheet>;
    using Color = std::shared_ptr<ID3DRenderTarget>;
    using Depth = std::shared_ptr<ID3DDepthStencil>;

    // These intrusive lists track resources held by the caller. Only the
    // vertex format cache owns the entries referenced from its collection.
    template<class T> struct List : gpg::DListNode {
        ~List() { Unlink(); }
        void PushFront(T* object) {
            auto* node = static_cast<gpg::DListNode*>(object);
            node->Unlink();
            node->mPrev = this;
            node->mNext = mNext;
            mNext->mPrev = node;
            mNext = node;
        }
        template<class F> void Each(F visit) {
            for (auto* p = mNext; p != this; p = p->mNext) visit(*static_cast<T*>(p));
        }
    };
    uint32_t mSkipLevels = 0;
    List<CD3DVertexSheet> mStaticVertices, mDynamicVertices;                      // +0x3c, +0x7c
    List<CD3DIndexSheet> mStaticIndices, mDynamicIndices;                         // +0xbc, +0xe8
    List<CD3DRenderTarget> mColors;                                              // +0x114
    List<CD3DDepthStencil> mDepths;                                              // +0x14c
    List<RD3DTextureResource> mFileTextures;                                     // +0x188
    List<CD3DDynamicTextureSheet> mDynamicTextures;                              // +0x190
    std::vector<std::unique_ptr<CD3DVertexFormat>> mFormats;                      // +0x200
    D3DResourceCalls mCalls;
    std::unique_ptr<CD3DTextureResourceFactory> mFiles;
    std::unique_ptr<CD3DDeferredTextureResourceFactory> mDeferred;

    void OnDiskEvent(const SDiskWatchEvent&) override;                          // 0x447120
    Texture File(std::shared_ptr<RD3DTextureResource>);
public:
    explicit CD3DDeviceResources(D3DResourceCalls calls = {});                  // 0x444fb0
    ~CD3DDeviceResources() override;                                            // 0x445280
    void RestoreResources(bool initial) override;                               // 0x445390
    void LoseResources() override;                                              // 0x4454d0
    void ShutdownResources() override;                                          // 0x4456f0
    void ResetCache() override;
    std::unique_ptr<D3DShaderLibrary> CreateShaders(const char* path) override;

    void SetSkipLevels(uint32_t) override;                                      // 0x4458f0
    uint32_t GetSkipLevels() const override { return mSkipLevels; }             // 0x445930
    Color CreateRenderTarget(const gpg::gal::RenderTargetContext&) override;    // 0x445940
    Color CreateRenderTarget(uint32_t w, uint32_t h, uint32_t format) override; // 0x445990
    Depth CreateDepthStencil(uint32_t w, uint32_t h, uint32_t format) override; // 0x445a90
    CD3DVertexFormat* GetVertexFormat(uint32_t type) override;                  // 0x445b90
    CD3DVertexSheet* CreateVertexSheet(uint32_t usage, uint32_t count,
                                       ID3DVertexFormat*) override;             // 0x445c60
    CD3DVertexStream* CreateVertexStream(uint32_t usage, uint32_t stream,
                                         uint32_t count, ID3DVertexFormat*) override; // 0x445ce0
    CD3DVertexSheet* CreateVertexSheet(uint32_t usage, uint32_t count,
                                       ID3DVertexFormat*, ID3DVertexStream* const*) override; // 0x445d90
    CD3DIndexSheet* CreateIndexSheet(uint32_t usage, uint32_t count) override;  // 0x445e10

    Texture LoadCachedTexture(const char*, ResourceWatcher* watcher, bool fallback) override; // 0x445e80
    static void ClearTextureCache();                                            // 0x4460d0
    Texture LoadTexture(const char*, ResourceWatcher* watcher, bool fallback) override; // 0x446110
    Texture LoadDeferredTexture(const char*, ResourceWatcher* watcher, bool fallback) override; // 0x4462c0
    std::shared_ptr<DeferredResource> RequestTexture(const char*) override;     // 0x446430
    Texture LoadUncachedTexture(const char*) override;                          // 0x4464d0
    Texture LoadTextureBytes(const char*, const void*, size_t) override;        // 0x446680
    Texture CreateDynamicTexture(uint32_t w, uint32_t h, uint32_t format) override; // 0x446770
    Texture CreateTexture(uint32_t w, uint32_t h, uint32_t format,
                          bool alternate = false) override;                     // 0x446930, 0x446a70
    Texture CreateTextureWithUsage(uint32_t w, uint32_t h, uint32_t format,
                                   uint32_t usage, bool alternate) override;    // 0x446bb0
    void UpdateTexture(Texture src, Texture dst) override;                      // 0x446cb0
    Texture Readback(ID3DRenderTarget& target, Texture previous) override;      // 0x446db0
    void DumpPreloadedTextures(gpg::Stream&) override;                          // 0x4472d0
    void RegisterTextureFactories();                                            // 0x447530
};
} // namespace Moho
