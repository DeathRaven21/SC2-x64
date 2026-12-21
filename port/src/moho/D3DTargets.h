#pragma once
#include "D3DResources.h"
#include "gpg/DListNode.h"

namespace Moho {

class CD3DDevice;

struct CD3DRenderTarget final : ID3DRenderTarget, gpg::DListNode {
    using Target = std::shared_ptr<gpg::gal::RenderTarget>;
    CD3DDevice* mDevice;
    gpg::gal::RenderTargetContext mContext;
    Target mTarget;

    CD3DRenderTarget(CD3DDevice* device = nullptr, Target target = {})            // 0x443c20
        : mDevice(device), mTarget(std::move(target)) {}
    CD3DRenderTarget(const CD3DRenderTarget&) = delete;
    CD3DRenderTarget& operator=(const CD3DRenderTarget&) = delete;
    ~CD3DRenderTarget() override { Release(); Unlink(); }                       // 0x443cb0
    Target GetTarget() const override { return mTarget; }                        // 0x443e50
    bool Create() {                                                              // 0x443d50
        mTarget = gpg::gal::CreateRenderTarget(mContext);
        return bool(mTarget);
    }
    void Release() { mTarget.reset(); }                                          // 0x443e00
    bool Configure(CD3DDevice* device, uint32_t width, uint32_t height, uint32_t format) { // 0x443e10
        Release();
        mDevice = device;
        mContext.width = width;
        mContext.height = height;
        mContext.format = format;
        mContext.option1c = 0;
        mContext.asTexture = true;
        return Create();
    }
};

struct CD3DDepthStencil final : ID3DDepthStencil, gpg::DListNode {
    using Target = std::shared_ptr<gpg::gal::DepthStencilTarget>;
    CD3DDevice* mDevice;
    gpg::gal::DepthStencilTargetContext mContext;
    Target mTarget;

    CD3DDepthStencil(CD3DDevice* device = nullptr, Target target = {})            // 0x443f00
        : mDevice(device), mTarget(std::move(target)) {}
    CD3DDepthStencil(const CD3DDepthStencil&) = delete;
    CD3DDepthStencil& operator=(const CD3DDepthStencil&) = delete;
    ~CD3DDepthStencil() override { Release(); Unlink(); }                       // 0x443fa0
    Target GetDepth() const override { return mTarget; }                         // 0x444170
    bool Create() {                                                              // 0x444040
        mTarget = gpg::gal::CreateDepthStencilTarget(mContext);
        return true;
    }
    void Release() { mTarget.reset(); }                                          // 0x444120
    bool Configure(CD3DDevice* device, uint32_t width, uint32_t height, uint32_t format) { // 0x444130
        Release();
        mDevice = device;
        mContext.width = width;
        mContext.height = height;
        mContext.format = format;
        return Create();
    }
};

} // namespace Moho
