#pragma once
#include "D3DResources.h"
#include "gpg/DListNode.h"
#include "gpg/GraphicsBuffer.h"
#include "gpg/VertexFormat.h"

namespace Moho {
class CD3DDevice;

class CD3DVertexFormat final : public ID3DVertexFormat {
    std::shared_ptr<gpg::gal::VertexFormat> mFormat;
public:
    explicit CD3DVertexFormat(uint32_t type) { Load(type); }
    void Load(uint32_t type);                                                       // 0x441be0
    uint32_t Type() const;
    uint32_t GetStreamCount() const override;                                       // 0x4441c0
    uint32_t GetStride(uint32_t stream) const override;                             // 0x4441d0
    void Bind() override;                                                          // 0x4441e0
};

class CD3DIndexSheet final : public ID3DIndexSheet, public gpg::DListNode {
    CD3DDevice* mDevice;
    std::shared_ptr<gpg::gal::IndexBuffer> mBuffer;
    gpg::gal::IndexBufferContext mContext;
public:
    CD3DIndexSheet(CD3DDevice*, uint32_t count, uint32_t usage);                     // 0x444240
    CD3DIndexSheet(const CD3DIndexSheet&) = delete;
    CD3DIndexSheet& operator=(const CD3DIndexSheet&) = delete;
    ~CD3DIndexSheet() override;                                                     // 0x444330
    bool Create();                                                                 // 0x4443d0
    void Reset() { mBuffer.reset(); }                                              // 0x447bc0
    CD3DDevice* GetDevice() const { return mDevice; }                               // 0x444510
    uint32_t GetUsage() const;                                                     // 0x444520
    std::shared_ptr<gpg::gal::IndexBuffer> GetBuffer() const { return mBuffer; }    // 0x444540
    uint32_t GetCount() const override;                                            // 0x444590
    bool Resize(uint32_t count);                                                   // 0x4445a0
    void* Lock(uint32_t first, uint32_t count, bool noOverwrite = false,
               bool discard = false) override;                                     // 0x4445e0
    void Unlock() override;                                                        // 0x444620
    void Bind() override;                                                          // 0x444630
    void Unbind() override {}                                                      // 0x444680
};

class CD3DVertexStream final : public ID3DVertexStream {
    friend class CD3DVertexSheet;
    CD3DDevice* mDevice;
    gpg::gal::VertexBufferContext mContext;
    std::shared_ptr<gpg::gal::VertexBuffer> mBuffer;
public:
    CD3DVertexStream(CD3DDevice*, uint32_t count, uint32_t stride, uint32_t usage);  // 0x444690
    ~CD3DVertexStream() override = default;                                         // 0x444740
    CD3DDevice* GetDevice() const { return mDevice; }
    bool Create();                                                                 // 0x4447d0
    void Reset() { mBuffer.reset(); }                                              // 0x447c60
    std::shared_ptr<gpg::gal::VertexBuffer> GetBuffer() const override {
        return mBuffer;                                                            // 0x4448d0
    }
    void* Lock(uint32_t first, uint32_t count, bool noOverwrite = false,
               bool discard = false) override;                                     // 0x444920
    void Unlock() override;                                                        // 0x444970
};

class CD3DVertexSheet final : public ID3DVertexSheet, public gpg::DListNode {
    CD3DDevice* mDevice;
    ID3DVertexFormat* mFormat;
    uint32_t mCount, mUsage;
    // A stream supplied by the caller survives both a reset and sheet destruction.
    struct Stream {
        ID3DVertexStream* ptr;
        std::unique_ptr<CD3DVertexStream> owned;
    };
    std::vector<Stream> mStreams;
public:
    CD3DVertexSheet(CD3DDevice*, ID3DVertexFormat*, uint32_t count, uint32_t usage,
                   ID3DVertexStream* const* streams = nullptr);                     // 0x444980
    CD3DVertexSheet(const CD3DVertexSheet&) = delete;
    CD3DVertexSheet& operator=(const CD3DVertexSheet&) = delete;
    ~CD3DVertexSheet() override;                                                    // 0x444b90
    bool Create();                                                                 // 0x444ca0
    void Reset();                                                                  // 0x444d40
    bool IsStatic() const;                                                         // 0x444dc0
    CD3DDevice* GetDevice() const { return mDevice; }                               // 0x444e10
    uint32_t GetUsage() const { return mUsage; }                                   // 0x444e20
    ID3DVertexFormat* GetFormat() const { return mFormat; }                         // 0x444e30
    uint32_t GetCount() const override { return mCount; }                           // 0x444e40
    bool Resize(uint32_t count);                                                   // 0x444e50
    uint32_t GetStreamCount() const { return uint32_t(mStreams.size()); }          // 0x444f00
    ID3DVertexStream* GetStream(uint32_t index = 0) const override;                 // 0x444f10
    void Bind() override;                                                          // 0x444f30
    void Unbind() override {}                                                      // 0x444fa0
};
} // namespace Moho
