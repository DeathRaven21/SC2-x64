#include "D3DTextureSheet.h"
#include "gpg/Stream.h"

namespace Moho {
namespace gal = gpg::gal;

CD3DDynamicTextureSheet::CD3DDynamicTextureSheet(CD3DDevice* device, uint32_t width, uint32_t height,
                                                 uint32_t format, uint32_t usage, bool alternate)
    : mDevice(device), mAlternate(alternate) {
    mContext.source = 2;
    mContext.width = width;
    mContext.height = height;
    mContext.format = format;
    mContext.usage = usage;
    mContext.levels = alternate ? 0 : 1;
}
bool CD3DDynamicTextureSheet::Create() {
    mTexture = gal::CreateTexture(mContext);
    return bool(mTexture);
}
gpg::Vector3 CD3DDynamicTextureSheet::GetSize() const {
    if (!mTexture) return {};
    const auto& c = mTexture->GetContext();
    return {float(int32_t(c.width)),float(int32_t(c.height)),0};
}
uint32_t CD3DDynamicTextureSheet::GetOption50() const {
    return mTexture ? mTexture->GetContext().option50 : 0;
}
bool CD3DDynamicTextureSheet::Map(const gpg::Rect2i& region, uint32_t flags,
                                  uint32_t& pitch, void*& pixels) {
    if (!mTexture) return false;
    auto lock = mTexture->Lock(0,region,flags);
    if (!lock.pixels) return false;
    pitch = lock.pitch;
    pixels = lock.pixels;
    return true;
}
bool CD3DDynamicTextureSheet::Lock(uint32_t& pitch, void*& pixels) {
    const bool discard = mTexture && mTexture->GetContext().usage == 2;
    return Map({},discard ? gal::TextureLock::Discard : 0u,pitch,pixels);
}
bool CD3DDynamicTextureSheet::LockRegion(const gpg::Rect2i& region, uint32_t& pitch, void*& pixels) {
    return Map(region,0,pitch,pixels);
}
bool CD3DDynamicTextureSheet::Unlock() {
    return mTexture && mTexture->Unlock(0);
}

bool CD3DDynamicTextureSheet::Read(gpg::Stream& stream) {
    uint32_t size = 0;
    if (stream.ReadBlock(reinterpret_cast<char*>(&size),sizeof size) != sizeof size) return false;
    auto bytes = gpg::AllocMemBuffer(size);
    stream.ReadBlock(bytes.mBegin,size);
    mContext.bytes = bytes;
    mContext.source = 1;
    return Create();
}
bool CD3DDynamicTextureSheet::Write(gpg::Stream& stream, bool prefix) {
    if (!mTexture) return false;
    gpg::MemBuffer<char> bytes;
    mTexture->ToDDS(bytes);
    const auto size = uint32_t(bytes.Size());
    if (prefix) stream.WriteBlock(reinterpret_cast<const char*>(&size),sizeof size);
    stream.WriteBlock(bytes.mBegin,size);
    return true;
}
} // namespace Moho
