#pragma once
#include "D3DResources.h"
#include "ResourceFactory.h"
#include "gpg/DListNode.h"
#include "gpg/Texture.h"
#include <functional>

namespace Moho {

using TextureFileReader=std::function<gpg::MemBuffer<const char>(const char*)>;
void RegisterD3DTextureTypes();

class RD3DTextureResource final : public ID3DTextureSheet, public gpg::DListNode {
public:
    RD3DTextureResource(ID3DDeviceResources&,const char* path);                   // 0x442120
    RD3DTextureResource(ID3DDeviceResources&,const char* path,const void*,std::size_t); // 0x4421a0
    RD3DTextureResource(const RD3DTextureResource&)=delete;
    RD3DTextureResource& operator=(const RD3DTextureResource&)=delete;
    ~RD3DTextureResource() override;                                              // 0x4423d0

    bool SetBytes(gpg::MemBuffer<const char>);                                    // 0x442470
    bool Create() const;                                                         // 0x442530
    void Reload(const TextureFileReader&);                                       // 0x442620
    gpg::Vector3 GetSize() const override;                                       // 0x442760
    std::pair<uint32_t,uint32_t> GetDimensions() const override;                 // 0x4427b0
    uint32_t GetOption50() const override;                                       // 0x4427f0
    bool IsReady() const override { return true; }                               // 0x441970
    std::shared_ptr<gpg::gal::Texture> GetTexture() const override;              // 0x442810
    bool Lock(uint32_t&,void*&) override { Create(); return false; }             // 0x442850
    bool LockRegion(const gpg::Rect2i&,uint32_t&,void*&) override { Create(); return false; }
    bool Unlock() override { Create(); return false; }                            // 0x442870
    bool Read(gpg::Stream&) override { Create(); return false; }                 // 0x442880
    bool Write(gpg::Stream&,bool) override { Create(); return false; }           // 0x442890

    mutable gpg::gal::TextureContext mContext;                                    // +0x0c
    mutable std::shared_ptr<gpg::gal::Texture> mTexture;                         // +0x60
private:
    ID3DDeviceResources& mResources;
};

class RD3DDeferredTextureResource final : public ID3DTextureSheet, public gpg::DListNode {
public:
    RD3DDeferredTextureResource(ID3DDeviceResources&,std::shared_ptr<DeferredResource>); // 0x442e80
    RD3DDeferredTextureResource(const RD3DDeferredTextureResource&)=delete;
    RD3DDeferredTextureResource& operator=(const RD3DDeferredTextureResource&)=delete;
    ~RD3DDeferredTextureResource() override;                                      // 0x442f80

    bool IsReady() const override;                                                // 0x443050
    // An initial view can demand a pending sheet through the foreground
    // loader. The ordinary per-frame IsReady check remains nonblocking.
    void FinishLoad() const;
    std::size_t ByteCount() const;                                               // 0x4431b0
    gpg::Vector3 GetSize() const override;                                       // 0x443220
    std::pair<uint32_t,uint32_t> GetDimensions() const override;                 // 0x443280
    uint32_t GetOption50() const override;                                       // 0x4432c0
    std::shared_ptr<gpg::gal::Texture> GetTexture() const override;              // 0x4432e0
    bool Lock(uint32_t&,void*&) override { IsReady(); return false; }            // 0x443330
    bool LockRegion(const gpg::Rect2i&,uint32_t&,void*&) override { IsReady(); return false; }
    bool Unlock() override { IsReady(); return false; }                          // 0x443350
    bool Read(gpg::Stream&) override { IsReady(); return false; }                // 0x443360
    bool Write(gpg::Stream&,bool) override { IsReady(); return false; }          // 0x443370

    std::shared_ptr<DeferredResource> mRequest;                                   // +0x0c
    mutable std::shared_ptr<ID3DTextureSheet> mSheet;                           // +0x14
private:
    ID3DDeviceResources& mResources;
};

class CD3DTextureResourceFactory final
    : public ResourceFactoryPreload<RD3DTextureResource,gpg::MemBuffer<const char>> {
public:
    CD3DTextureResourceFactory(ID3DDeviceResources& resources,TextureFileReader read,
                               ResourceFactoryHost* host=nullptr)
        : ResourceFactoryPreload(host),mResources(resources),mRead(std::move(read)) {}
    std::shared_ptr<RD3DTextureResource> Load(const char*) override;               // 0x4428a0
    std::shared_ptr<gpg::MemBuffer<const char>> Preload(const char*) override;    // 0x442a40
    std::shared_ptr<RD3DTextureResource> Finalize(const char*,
        std::shared_ptr<gpg::MemBuffer<const char>>) override;                     // 0x442b30
private:
    ID3DDeviceResources& mResources;
    TextureFileReader mRead;
};

class CD3DDeferredTextureResourceFactory final
    : public ResourceFactoryPreload<RD3DDeferredTextureResource,gpg::MemBuffer<const char>> {
public:
    CD3DDeferredTextureResourceFactory(ID3DDeviceResources& resources,ResourceFactoryHost* host)
        : ResourceFactoryPreload(host),mResources(resources),mRequests(host) {}
    std::shared_ptr<RD3DDeferredTextureResource> Load(const char*) override;       // 0x443380
    std::shared_ptr<gpg::MemBuffer<const char>> Preload(const char*) override { return {}; }
    std::shared_ptr<RD3DDeferredTextureResource> Finalize(const char*,
        std::shared_ptr<gpg::MemBuffer<const char>>) override { return {}; }       // 0x4434f0
private:
    ID3DDeviceResources& mResources;
    ResourceFactoryHost* mRequests;
};

} // namespace Moho
