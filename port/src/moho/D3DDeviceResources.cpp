#include "D3DDeviceResources.h"
#include "D3DDevice.h"
#include "D3DShaderLibrary.h"
#include "WorldParticles.h"
#include "Disk.h"
#include "DiskWatch.h"
#include "gpg/Log.h"
#include "gpg/RenderTargets.h"

namespace Moho {
namespace gal = gpg::gal;

CD3DDeviceResources::CD3DDeviceResources(D3DResourceCalls calls)
    : CDiskWatchListener(calls.watch ? calls.watch : &CDiskWatchService::Instance().Host(),
                         "*.dds;*.tga;*.bmp;*.jpg;*.png;*.hlsl"),
      mCalls(std::move(calls)) {
    if (!mCalls.read) mCalls.read = DISK_ReadFile;
}
CD3DDeviceResources::~CD3DDeviceResources() = default;

void CD3DDeviceResources::RestoreResources(bool initial) {
    mDynamicVertices.Each([](auto& v) { v.Create(); });
    mDynamicIndices.Each([](auto& i) { i.Create(); });
    mColors.Each([](auto& c) { c.Create(); });
    mDepths.Each([](auto& d) { d.Create(); });
    mDynamicTextures.Each([](auto& t) { t.Create(); });
    if (initial) {
        if (mDevice && mDevice->GetShaders()) mDevice->GetShaders()->Recompile();
        gpg::LOG_Printf("SHADERS COMPILED");
    }
}
void CD3DDeviceResources::LoseResources() {
    mDynamicVertices.Each([](auto& v) { v.Reset(); });
    mDynamicIndices.Each([](auto& i) { i.Reset(); });
    mColors.Each([](auto& c) { c.Release(); });
    mDepths.Each([](auto& d) { d.Release(); });
    mDynamicTextures.Each([](auto& t) { t.Reset(); });
}
void CD3DDeviceResources::ShutdownResources() {
    // The original releases these layouts in insertion order.
    for (auto& format : mFormats) format.reset();
    mFormats.clear();
}
void CD3DDeviceResources::ResetCache() {
    if (mCalls.resetCache) mCalls.resetCache();
    else PARTICLES_ResetCache();
}
std::unique_ptr<D3DShaderLibrary> CD3DDeviceResources::CreateShaders(const char* path) {
    return mCalls.shaders ? mCalls.shaders(path) : std::make_unique<CD3DShaderLibrary>(path);
}

CD3DDeviceResources::Color CD3DDeviceResources::CreateRenderTarget(
    const gal::RenderTargetContext& context) {
    return CreateRenderTarget(context.width,context.height,context.format);
}
CD3DDeviceResources::Color CD3DDeviceResources::CreateRenderTarget(uint32_t w,uint32_t h,
                                                                    uint32_t format) {
    auto color = std::make_shared<CD3DRenderTarget>();
    if (!color->Configure(mDevice,w,h,format)) return {};
    mColors.PushFront(color.get());
    return color;
}
CD3DDeviceResources::Depth CD3DDeviceResources::CreateDepthStencil(uint32_t w,uint32_t h,
                                                                    uint32_t format) {
    auto depth = std::make_shared<CD3DDepthStencil>();
    if (!depth->Configure(mDevice,w,h,format)) return {};
    mDepths.PushFront(depth.get());
    return depth;
}
CD3DVertexFormat* CD3DDeviceResources::GetVertexFormat(uint32_t type) {
    for (auto& format : mFormats) if (format->Type() == type) return format.get();
    mFormats.push_back(std::make_unique<CD3DVertexFormat>(type));
    return mFormats.back().get();
}
CD3DVertexSheet* CD3DDeviceResources::CreateVertexSheet(uint32_t usage,uint32_t n,
                                                        ID3DVertexFormat* layout) {
    return CreateVertexSheet(usage,n,layout,nullptr);
}
CD3DVertexSheet* CD3DDeviceResources::CreateVertexSheet(uint32_t usage,uint32_t n,
                                                        ID3DVertexFormat* layout,
                                                        ID3DVertexStream* const* streams) {
    if (!layout) return nullptr;
    auto sheet = std::make_unique<CD3DVertexSheet>(mDevice,layout,n,usage,streams);
    // 0x445840 looks at the GAL usage of every stream, including borrowed ones.
    (sheet->IsStatic() ? mStaticVertices : mDynamicVertices).PushFront(sheet.get());
    return sheet.release();
}
CD3DVertexStream* CD3DDeviceResources::CreateVertexStream(uint32_t usage,uint32_t stream,
                                                          uint32_t n,ID3DVertexFormat* layout) {
    if (!layout || stream >= layout->GetStreamCount()) return nullptr;
    auto result = std::make_unique<CD3DVertexStream>(mDevice,n,layout->GetStride(stream),usage);
    result->Create();
    return result.release();
}
CD3DIndexSheet* CD3DDeviceResources::CreateIndexSheet(uint32_t usage,uint32_t count) {
    auto sheet = std::make_unique<CD3DIndexSheet>(mDevice,count,usage);
    (sheet->GetUsage() ? mDynamicIndices : mStaticIndices).PushFront(sheet.get()); // 0x445890
    return sheet.release();
}

CD3DDeviceResources::Texture CD3DDeviceResources::CreateDynamicTexture(
    uint32_t w,uint32_t h,uint32_t format) {
    auto sheet = std::make_shared<CD3DDynamicTextureSheet>(mDevice,w,h,format,2,false);
    mDynamicTextures.PushFront(sheet.get());
    sheet->Create();
    return sheet;
}
CD3DDeviceResources::Texture CD3DDeviceResources::CreateTexture(
    uint32_t w,uint32_t h,uint32_t format,bool alternate) {
    return CreateTextureWithUsage(w,h,format,1,alternate);
}
CD3DDeviceResources::Texture CD3DDeviceResources::CreateTextureWithUsage(
    uint32_t w,uint32_t h,uint32_t format,uint32_t usage,bool alternate) {
    // Even usage 2 on this overload is outside the device-loss list.
    auto sheet = std::make_shared<CD3DDynamicTextureSheet>(mDevice,w,h,format,usage,alternate);
    sheet->Create();
    return sheet;
}
void CD3DDeviceResources::UpdateTexture(Texture src, Texture dst) {
    if (mDevice && mDevice->GetRenderer() && src && dst) mDevice->UpdateTexture(src,dst);
}
CD3DDeviceResources::Texture CD3DDeviceResources::Readback(ID3DRenderTarget& target, Texture previous) {
    gal::RenderTargetContext desc;
    {
        auto surface = target.GetTarget();
        if (!surface) return {};
        desc = surface->GetContext();
    }
    bool reuse = false;
    if (previous) {
        auto texture = previous->GetTexture();
        if (texture) {
            const auto& c = texture->GetContext();
            reuse = c.width == desc.width && c.height == desc.height;
        }
    }
    if (!reuse) previous = CreateTextureWithUsage(desc.width,desc.height,2,3,false);
    if (mDevice && mDevice->GetRenderer()) mDevice->Readback(target,*previous);
    return previous;
}
} // namespace Moho
