#pragma once
#include "BatchTexture.h"
#include <string>
#include <utility>

namespace Moho {

struct ResourceFactoryHost;

class CD3DSolidBatchTexture final : public CD3DBatchTexture {
public:
    void CopyTo(void* dest, uint32_t pitch) const override;                       // 0x44d320
    uint8_t AlphaAt(uint32_t, uint32_t) const override { return uint8_t(mColor >> 24); } // 0x44d3a0
    uint32_t Color() const { return mColor; }

private:
    friend class BatchTextureCache;
    explicit CD3DSolidBatchTexture(uint32_t color) : CD3DBatchTexture(4, 4, 1), mColor(color) {}
    uint32_t mColor;
};

class CD3DFileBatchTexture final : public CD3DRawBatchTexture {
public:
    const std::string& Name() const { return mKey.second; }
private:
    friend class BatchTextureCache;
    using Key = std::pair<uint32_t, std::string>;
    CD3DFileBatchTexture(std::shared_ptr<SBatchTextureData> data, Key key)
        : CD3DRawBatchTexture(std::move(data), key.first), mKey(std::move(key)) {} // 0x44dd80
    Key mKey;
    bool mCached = false;
};

class BatchTextureCache {
public:
    using SolidPtr = std::shared_ptr<CD3DSolidBatchTexture>;
    using FilePtr = std::shared_ptr<CD3DFileBatchTexture>;
    explicit BatchTextureCache(ResourceFactoryHost* host = nullptr);
    static BatchTextureCache& Get();
    SolidPtr Solid(uint32_t argb);                                                // 0x44d3d0
    FilePtr File(const char* name, uint32_t border);                              // 0x44e090
    FilePtr File(ResourceFactoryHost& host, const char* name, uint32_t border);

    std::size_t SolidCount() const;
    std::size_t FileCount() const;
    std::size_t UnusedCount() const;

private:
    struct State;
    std::shared_ptr<State> mState;
    ResourceFactoryHost* mHost;
};

} // namespace Moho
