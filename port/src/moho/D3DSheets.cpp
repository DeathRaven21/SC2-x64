#include "D3DSheets.h"
#include "D3DDevice.h"

namespace Moho {
namespace gal = gpg::gal;
namespace {
uint32_t Flags(bool noOverwrite, bool discard) {
    return (noOverwrite ? gal::VertexBuffer::NoOverwrite : 0u)
         | (discard ? gal::VertexBuffer::Discard : 0u);
}
gal::Renderer* Renderer() {
    return dynamic_cast<gal::Renderer*>(gal::Device::GetInstance());
}
} // namespace

void CD3DVertexFormat::Load(uint32_t type) {
    mFormat = gal::GetVertexFormat(type);
}
uint32_t CD3DVertexFormat::Type() const {
    return mFormat ? mFormat->Type() : gal::VertexFormat::Empty;
}
uint32_t CD3DVertexFormat::GetStreamCount() const {
    return mFormat ? uint32_t(mFormat->Strides().size()) : 0;
}
uint32_t CD3DVertexFormat::GetStride(uint32_t stream) const {
    return stream < GetStreamCount() ? mFormat->Strides()[stream] : 0;
}
void CD3DVertexFormat::Bind() {
    if (auto* r = Renderer()) r->SetLayout(mFormat);
}

CD3DIndexSheet::CD3DIndexSheet(CD3DDevice* device, uint32_t count, uint32_t usage)
    : mDevice(device), mContext(count) {
    mContext.usage = usage ? 2 : 1;
    if (device) Create();
}
CD3DIndexSheet::~CD3DIndexSheet() {
    Reset();
    Unlink();
}
bool CD3DIndexSheet::Create() {
    if (!mBuffer) mBuffer = gal::CreateIndexBuffer(mContext);
    return bool(mBuffer);
}
uint32_t CD3DIndexSheet::GetUsage() const {
    return (mBuffer ? mBuffer->GetContext() : mContext).usage != 1;
}
uint32_t CD3DIndexSheet::GetCount() const {
    return (mBuffer ? mBuffer->GetContext() : mContext).count;
}
bool CD3DIndexSheet::Resize(uint32_t count) {
    if (mBuffer && GetCount() == count) return true;
    Reset();
    mContext.count = count;
    return Create();
}
void* CD3DIndexSheet::Lock(uint32_t first, uint32_t count, bool noOverwrite, bool discard) {
    return mBuffer ? mBuffer->Lock(first*2, count*2, Flags(noOverwrite,discard)) : nullptr;
}
void CD3DIndexSheet::Unlock() {
    if (mBuffer) mBuffer->Unlock();
}
void CD3DIndexSheet::Bind() {
    if (auto* r = mDevice ? mDevice->GetRenderer() : nullptr) r->SetIndexBuffer(mBuffer);
}

CD3DVertexStream::CD3DVertexStream(CD3DDevice* d, uint32_t n, uint32_t stride, uint32_t usage)
    : mDevice(d), mContext(1,n,stride,usage ? 2 : 1) {}
bool CD3DVertexStream::Create() {
    if (!mBuffer && mContext.count) mBuffer = gal::CreateVertexBuffer(mContext);
    return bool(mBuffer);
}
void* CD3DVertexStream::Lock(uint32_t first, uint32_t count, bool noOverwrite, bool discard) {
    if (!mBuffer) return nullptr;
    const auto stride = mBuffer->GetContext().stride;
    return mBuffer->Lock(first*stride, count*stride, Flags(noOverwrite,discard));
}
void CD3DVertexStream::Unlock() {
    if (mBuffer) mBuffer->Unlock();
}

CD3DVertexSheet::CD3DVertexSheet(CD3DDevice* d, ID3DVertexFormat* format, uint32_t count,
                                 uint32_t usage, ID3DVertexStream* const* streams)
    : mDevice(d), mFormat(format), mCount(count), mUsage(usage) {
    if (!d || !format) return;
    mStreams.resize(format->GetStreamCount());
    for (uint32_t i = 0; i < mStreams.size(); ++i) {
        auto& s = mStreams[i];
        if (streams && streams[i]) {
            s.ptr = streams[i];
        } else {
            s.owned = std::make_unique<CD3DVertexStream>(d,count,format->GetStride(i),usage);
            s.ptr = s.owned.get();
        }
    }
    Create();
}
CD3DVertexSheet::~CD3DVertexSheet() {
    Reset();
    Unlink();
}
bool CD3DVertexSheet::Create() {
    // Complete the pass even if a previous stream failed.
    bool ok = true;
    for (auto& s : mStreams) if (s.owned && !s.owned->Create()) ok = false;
    return ok;
}
void CD3DVertexSheet::Reset() {
    for (auto& s : mStreams) if (s.owned) s.owned->Reset();
}
bool CD3DVertexSheet::IsStatic() const {
    for (auto& s : mStreams) {
        const auto buffer = s.ptr->GetBuffer();
        if (!buffer || buffer->GetContext().usage != 1) return false;
    }
    return true;
}
bool CD3DVertexSheet::Resize(uint32_t count) {
    if (mCount == count) return true;
    Reset();
    mCount = count;
    // The game commits the count and clears owned buffers before checking
    // for borrowed streams. A failed resize consequently changes the sheet.
    for (auto& s : mStreams) {
        if (!s.owned) return false;
        s.owned->mContext.count = count;
    }
    return Create();
}
ID3DVertexStream* CD3DVertexSheet::GetStream(uint32_t index) const {
    return index < mStreams.size() ? mStreams[index].ptr : nullptr;
}
void CD3DVertexSheet::Bind() {
    auto* r = Renderer();
    if (!mFormat || !r) return;
    mFormat->Bind();
    for (uint32_t i = 0; i < mStreams.size(); ++i)
        r->SetVertexBuffer(i,mStreams[i].ptr->GetBuffer(),1,0);
}
} // namespace Moho
