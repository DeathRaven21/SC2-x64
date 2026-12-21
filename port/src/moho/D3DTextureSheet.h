#pragma once
#include "D3DResources.h"
#include "gpg/DListNode.h"
#include "gpg/Texture.h"

namespace Moho {
class CD3DDevice;

class CD3DDynamicTextureSheet final : public ID3DTextureSheet, public gpg::DListNode {
    CD3DDevice* mDevice;
    std::shared_ptr<gpg::gal::Texture> mTexture;
    gpg::gal::TextureContext mContext;
    bool mAlternate;

    bool Map(const gpg::Rect2i&, uint32_t flags, uint32_t&, void*&);
public:
    CD3DDynamicTextureSheet(CD3DDevice*, uint32_t width, uint32_t height,
                            uint32_t format, uint32_t usage, bool alternate);     // 0x441a60
    CD3DDynamicTextureSheet(const CD3DDynamicTextureSheet&) = delete;
    CD3DDynamicTextureSheet& operator=(const CD3DDynamicTextureSheet&) = delete;
    ~CD3DDynamicTextureSheet() override { Unlink(); }                             // 0x441ae0
    CD3DDevice* GetDevice() const { return mDevice; }
    bool Alternate() const { return mAlternate; }
    gpg::Vector3 GetSize() const override;                                        // 0x443710
    std::pair<uint32_t,uint32_t> GetDimensions() const override { return {}; }     // 0x441b80
    uint32_t GetOption50() const override;                                       // 0x443760
    bool IsReady() const override { return true; }                               // 0x441ba0
    std::shared_ptr<gpg::gal::Texture> GetTexture() const override {
        return mTexture;                                                         // 0x443770
    }
    bool Lock(uint32_t& pitch, void*& pixels) override;                          // 0x4437a0
    bool LockRegion(const gpg::Rect2i&, uint32_t& pitch, void*& pixels) override; // 0x443820
    bool Unlock() override;                                                      // 0x443890
    bool Read(gpg::Stream&) override;                                            // 0x4438a0
    bool Write(gpg::Stream&, bool prefix) override;                              // 0x443ab0
    bool Create();                                                               // 0x447470
    void Reset() { mTexture.reset(); }                                           // 0x447520
};
} // namespace Moho
