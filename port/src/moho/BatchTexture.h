#pragma once
#include "gpg/DListNode.h"
#include "gpg/Dxt5.h"
#include <cstdint>
#include <functional>
#include <memory>
#include <vector>

namespace Moho {

class CD3DDevice;
struct TextureUV;
struct ID3DTextureSheet;

// 0x475430 reads a file into a shared view, GAL device slot +0x64
// converts it to DXT5. A missing decoder represents a missing device.
struct BatchTextureLoader {
    std::function<gpg::MemBuffer<const char>(const char*)> read;
    std::function<bool(const void*, std::size_t, gpg::MemBuffer<char>&, uint32_t&, uint32_t&)> decode = gpg::gal::ReadDxt5DDS;
};

struct SBatchTextureData {
    uint32_t width = 0, height = 0;
    std::vector<unsigned char> bytes;

    bool Assign(uint32_t w, uint32_t h, const void* source, uint32_t pitch); // 0x44d790
    bool Assign(const gpg::MemBuffer<char>& source);                         // 0x44d830
    void CopyTo(void* dest, uint32_t pitch) const;                           // 0x44d870
    static std::shared_ptr<SBatchTextureData> Load(const char*, const BatchTextureLoader&); // 0x44d8f0
};

class CD3DBatchTexture : public gpg::DListNode {
public:
    virtual ~CD3DBatchTexture();                                            // 0x44cee0
    virtual void CopyTo(void* dest, uint32_t pitch) const = 0;
    virtual uint8_t AlphaAt(uint32_t x, uint32_t y) const = 0;

    std::shared_ptr<ID3DTextureSheet> GetSheet(TextureUV& scale, TextureUV& bias, CD3DDevice& device); // 0x44d020
    uint32_t width, height, border;                                         // +0x0c, +0x10, +0x14
    std::shared_ptr<ID3DTextureSheet> sheet;                                // +0x18

    CD3DBatchTexture(const CD3DBatchTexture&) = delete;
    CD3DBatchTexture& operator=(const CD3DBatchTexture&) = delete;

protected:
    CD3DBatchTexture(uint32_t w, uint32_t h, uint32_t pad)
        : width(w - 2 * pad), height(h - 2 * pad), border(pad) {}
};

class CD3DRawBatchTexture : public CD3DBatchTexture {
public:
    explicit CD3DRawBatchTexture(std::shared_ptr<SBatchTextureData> data, uint32_t pad); // 0x44dac0
    void CopyTo(void* dest, uint32_t pitch) const override;                   // 0x44db20
    uint8_t AlphaAt(uint32_t x, uint32_t y) const override;                   // 0x44db30
    ~CD3DRawBatchTexture() override = default;                               // 0x44db70, 0x44db90

    static std::shared_ptr<CD3DRawBatchTexture> Create(uint32_t w, uint32_t h,
                                                      const void* blocks);  // 0x44dc10
    std::shared_ptr<SBatchTextureData> data;                                 // +0x20
};

} // namespace Moho
