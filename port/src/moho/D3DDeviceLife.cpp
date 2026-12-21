#include "D3DDevice.h"
#include "D3DTargets.h"
#include "CommandLine.h"
#include "gpg/MeshFormatter.h"

namespace Moho {
namespace gal = gpg::gal;
namespace {
// Process-wide latch, including across loss, reset and reinitialization.
bool presentNextFrame = false;                                                   // 0x18f7968

uint32_t Dimension(float value) {
    // 0x4341d0 sets x87 rounding to truncate, converts to a signed qword
    // and keeps its low half. Integer-indefinite also has a zero low half.
    return value >= -0x1p63f && value < 0x1p63f ? uint32_t(int64_t(value)) : 0;
}
} // namespace

CD3DDevice& CD3DDevice::Get() {
    static CD3DDevice device;
    return device;
}
void CD3DDevice::SetResources(std::unique_ptr<D3DDeviceServices> resources) {
    if (resources) resources->mDevice = this;
    mResources = std::move(resources);
}
void D3DDeviceServices::RestoreWindow(void* window) {
    ::ShowWindow(static_cast<HWND>(window),SW_RESTORE);
}

void CD3DDevice::Broadcast(const SD3DDeviceEvent& event) {                       // 0x434670
    // Detach the old list, then move each listener back before dispatch.
    // A callback may unsubscribe a pending listener, remove itself, or
    // subscribe a new listener that will wait for the next broadcast.
    List pending;
    pending.MoveToTailOf(&mListeners);
    mListeners.Unlink();
    while (!pending.Empty()) {
        auto* listener = static_cast<D3DDeviceListener*>(pending.mNext);
        Subscribe(*listener);
        listener->OnDeviceEvent(event);
    }
}

void CD3DDevice::AttachHeads(gal::Renderer& renderer, unsigned count) {
    for (unsigned i = 0; i < count; ++i) {
        auto output = renderer.GetHeadOutput(i);
        mColors[i] = std::make_shared<CD3DRenderTarget>(this,output.colors[0]);
        mDepths[i] = std::make_shared<CD3DDepthStencil>(this,output.depth);
    }
}
void CD3DDevice::ReleaseHeads(unsigned count) {
    // The current selection and outside owners may retain the wrapper.
    // Release its GAL reference even in that case.
    for (unsigned i = 0; i < count; ++i) {
        if (auto* color = dynamic_cast<CD3DRenderTarget*>(mColors[i].get())) color->Release();
        mColors[i].reset();
        if (auto* depth = dynamic_cast<CD3DDepthStencil*>(mDepths[i].get())) depth->Release();
        mDepths[i].reset();
    }
}

bool CD3DDevice::Initialize(ID3DDeviceClient& client, const CommandLine& args) {   // 0x430720
    auto* renderer = GetRenderer();
    if (!renderer || !mResources) return false;
    mClient = &client;
    if (args.Find("/softwareinstancing")) gal::MeshFormatter::hardwareInstancing = false;
    const auto& context = renderer->GetContext();
    unsigned count = context.HeadCount();
    if (!count || count > mColors.size()) return false;
    bool supported = true;
    for (const auto& head : context.heads) {
        supported &= head.SupportsDepth(3) || head.SupportsDepth(4) || head.SupportsDepth(6);
    }
    graphicsFidelitySupported = supported ? 2 : 1;
    shadowFidelitySupported = supported ? 4 : 1;
    AttachHeads(*renderer,count);
    mDefaultColor = std::make_shared<CD3DRenderTarget>();
    mDefaultDepth = std::make_shared<CD3DDepthStencil>();
    mResources->RestoreResources(true);
    mShaders = mResources->CreateShaders("/effects/global_constants.hlsl");
    if (!mShaders) return false;
    mShaders->Load();
    mPaintBackground = false;
    Broadcast({SD3DDeviceEvent::Created,true});
    mClient->OnDeviceCreated(true);
    Clear(0,false,0,1,0);
    mReady = true;
    return true;
}
bool CD3DDevice::Reset(const gal::DeviceContext& context) {                       // 0x430dc0
    mReady = false;
    auto* renderer = GetRenderer();
    // The incoming count also controls release, even when the count changes.
    const unsigned count = context.HeadCount();
    if (!renderer || !mClient || !mResources || !count || count > mColors.size()) return false;
    mClient->OnDeviceLost(false);
    Broadcast({SD3DDeviceEvent::Lost,false});
    mResources->LoseResources();
    mResources->ResetCache();
    ReleaseHeads(count);
    renderer->Reset(context);
    AttachHeads(*renderer,count);
    mResources->RestoreResources(false);
    mClient->OnDeviceCreated(false);
    Broadcast({SD3DDeviceEvent::Created,false});
    Clear(0,false,0,1,0);
    for (unsigned i = 1; i < count; ++i) mResources->RestoreWindow(context.GetHead(i).deviceWindow);
    if (mCursor.texture) renderer->SetCursor(mCursor);
    mReady = true;
    return true;
}
bool CD3DDevice::Reset() {                                                       // 0x431250
    auto* renderer = GetRenderer();
    return renderer && Reset(renderer->GetContext());
}
void CD3DDevice::Shutdown() {                                                    // 0x431280
    mReady = false;
    mClient->OnDeviceLost(true);
    Broadcast({SD3DDeviceEvent::Lost,true});
    mResources->LoseResources();
    mResources->ShutdownResources();
    mShaders.reset();
    auto count = GetRenderer()->GetContext().HeadCount();
    ReleaseHeads(count > mColors.size() ? unsigned(mColors.size()) : count);
    mCursor = {};
    gal::Device::Destroy();
}

void CD3DDevice::SetSamples(int32_t packed) {                                    // 0x432360
    auto context = GetRenderer()->GetContext();                                 // 0x433190
    for (auto& head : context.heads) {
        head.sampleType = uint32_t(packed >> 5);
        head.sampleQuality = uint32_t(packed) & 31;
    }
    Reset(context);
}
void CD3DDevice::RenderFrame() {                                                 // 0x4340e0
    if (!mReady) return;
    auto* renderer = GetRenderer();
    if (!renderer || !mClient) return;
    switch (renderer->Test()) {
    case gal::DeviceStatus::NeedsReset:
        Reset(renderer->GetContext());
        return;
    case gal::DeviceStatus::Lost:
        mInScene = false;
        return;
    default:
        break;
    }
    if (presentNextFrame) {
        renderer->Present(1);
        CountPresent();
    }
    if (mBlankFrame) BlankFrame();
    else mClient->Render();
    presentNextFrame = true;
}

CD3DDevice::Texture CD3DDevice::CloneTexture(Texture src, uint32_t format, bool alternate) { // 0x4341d0
    const auto size = src->GetSize();
    auto result = mResources->CreateTexture(Dimension(size.x),Dimension(size.y),format,alternate);
    if (result) CopyTexture(*src,*result,nullptr,nullptr);
    return result;
}

} // namespace Moho
