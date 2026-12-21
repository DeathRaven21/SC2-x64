#include "BatchTexture.h"
#include "DxtBlock.h"
#include <cstring>
#include <utility>

namespace Moho {

namespace {
constexpr std::size_t BlockCount(uint32_t pixels) { return (std::size_t(pixels) + 3) / 4; }
constexpr std::size_t RowBytes(uint32_t width) { return BlockCount(width) * 16; }
}

bool SBatchTextureData::Assign(uint32_t w, uint32_t h, const void* source, uint32_t pitch) {
    gpg::gal::Dxt5Layout layout;
    if (!source || !layout.Set(w, h)) return false;
    width = w;
    height = h;
    const auto row = layout.pitch;
    const auto rows = layout.rows;
    bytes.resize(layout.bytes);
    if (pitch == row) {
        std::memcpy(bytes.data(), source, bytes.size());
    } else {
        auto* src = static_cast<const unsigned char*>(source);
        for (std::size_t i = 0; i < rows; ++i)
            std::memcpy(bytes.data() + i * row, src + i * pitch, row);
    }
    return true;
}

bool SBatchTextureData::Assign(const gpg::MemBuffer<char>& source) {
    if (!source.mBegin) return false;
    bytes.resize(source.Size());
    if (!bytes.empty()) std::memcpy(bytes.data(), source.mBegin, bytes.size());
    return true;
}

void SBatchTextureData::CopyTo(void* dest, uint32_t pitch) const {
    auto* dst = static_cast<unsigned char*>(dest);
    const auto row = RowBytes(width);
    for (std::size_t i = 0; i < BlockCount(height); ++i)
        std::memcpy(dst + i * pitch, bytes.data() + i * row, row);
}

std::shared_ptr<SBatchTextureData> SBatchTextureData::Load(const char* path, const BatchTextureLoader& loader) {
    if (!path || !loader.decode || !loader.read) return {};
    const auto file = loader.read(path);
    gpg::MemBuffer<char> pixels;
    auto result = std::make_shared<SBatchTextureData>();
    // The caller tests the returned buffer, ignoring the decoder's boolean.
    loader.decode(file.mBegin, file.Size(), pixels, result->width, result->height);
    if (!result->Assign(pixels)) return {};
    return result;
}

CD3DBatchTexture::~CD3DBatchTexture() {
    sheet.reset();
    Unlink();
}

CD3DRawBatchTexture::CD3DRawBatchTexture(std::shared_ptr<SBatchTextureData> source, uint32_t pad)
    : CD3DBatchTexture(source->width, source->height, pad), data(std::move(source)) {}

void CD3DRawBatchTexture::CopyTo(void* dest, uint32_t pitch) const {
    data->CopyTo(dest, pitch);
}

uint8_t CD3DRawBatchTexture::AlphaAt(uint32_t x, uint32_t y) const {
    return Dxt5AlphaAt(data->bytes.data(), y + border, uint32_t(RowBytes(data->width)), x + border);
}

std::shared_ptr<CD3DRawBatchTexture> CD3DRawBatchTexture::Create(uint32_t w, uint32_t h, const void* blocks) {
    auto result = std::make_shared<SBatchTextureData>();
    if (!result->Assign(w, h, blocks, uint32_t(RowBytes(w)))) return {};
    return std::make_shared<CD3DRawBatchTexture>(std::move(result), 0);
}

} // namespace Moho
