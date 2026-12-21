#include "gpg/DeviceCaps10.h"
#include "gpg/RenderTargets.h"
#include "gpg/TextureD3D.h"

namespace gpg::gal {

static void Samples10(ID3D10Device* d, UINT vendor, std::vector<SampleMode>& samples) {
    samples.clear();
    constexpr auto format = DXGI_FORMAT_R8G8B8A8_UNORM;
    if (vendor==0x10de) { // 0xbb2aca
        const SampleMode candidates[]{
            {2,0,"2"},{4,4,"4"},{4,8,"8"},{8,8,"8Q"},{4,16,"16"},{8,16,"16Q"}
        };
        for (const auto& mode : candidates) {
            UINT levels = 0;
            if (FAILED(d->CheckMultisampleQualityLevels(format,mode.type,&levels))) continue;
            if (int32_t(levels)>int32_t(mode.quality)) {
                samples.push_back(mode);
            } else if (mode.type==8 && mode.quality==16 &&
                       SUCCEEDED(d->CheckMultisampleQualityLevels(format,16,&levels)) && levels>16) {
                samples.push_back({16,16,"16"});
            }
        }
    } else { // 0xbb30a2
        for (UINT n=2; n<=16; ++n) {
            UINT levels = 0;
            if (SUCCEEDED(d->CheckMultisampleQualityLevels(format,n,&levels)) && levels)
                samples.push_back({n,levels-1,std::to_string(n)});
        }
    }
}

DeviceContext QueryDeviceCaps10(ID3D10Device* d, const Adapters10& adapters, const DeviceContext& requested) {
    DeviceContext c; // 0xbb2740
    c = requested;
    c.maxPrimitiveCount = 0x10000;
    c.maxVertexIndex = 0xffff;
    c.supportsInstancing = true;
    c.vertexProfile = 4;
    c.pixelProfile = 8;
    for (size_t i=0; i<c.heads.size(); ++i) {
        auto& head = c.heads[i];
        // The original indexes adapters by head and uses the first output.
        // Requested display modes survive, but the two format lists are rebuilt.
        if (i<adapters.size() && !adapters[i].outputs.empty()) {
            for (const auto& m : adapters[i].outputs[0].modes) {
                auto rate = m.RefreshRate.Numerator;
                if (m.RefreshRate.Denominator) rate /= m.RefreshRate.Denominator;
                head.modes.push_back({m.Width,m.Height,rate});
            }
        }
        head.targetFormats.clear();
        for (uint32_t f=1; f<11; ++f) {
            UINT support = 0;
            if (d->CheckFormatSupport(DXGI_FORMAT(TargetFormat10(f)),&support)==S_OK &&
                (support&D3D10_FORMAT_SUPPORT_RENDER_TARGET))
                head.targetFormats.push_back(f);
        }
        head.textureFormats.clear();
        for (uint32_t f=1; f<20; ++f) {
            UINT support = 0;
            if (d->CheckFormatSupport(DXGI_FORMAT(NativeFormat10(f)),&support)==S_OK &&
                (support&D3D10_FORMAT_SUPPORT_TEXTURE2D))
                head.textureFormats.push_back(f);
        }
        DXGI_ADAPTER_DESC desc{};
        if (i<adapters.size() && adapters[i].adapter) adapters[i].adapter->GetDesc(&desc);
        Samples10(d,desc.VendorId,head.samples);
    }
    return c;
}

DXGI_SWAP_CHAIN_DESC SwapChainDesc10(const Head& head) { // 0xbb3510
    DXGI_SWAP_CHAIN_DESC desc{};
    desc.BufferDesc.Width = head.mode.width;
    desc.BufferDesc.Height = head.mode.height;
    desc.BufferDesc.RefreshRate = {head.fullscreen ? head.mode.refresh : 0,1};
    desc.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    desc.SampleDesc.Count = 1;
    desc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT | DXGI_USAGE_SHADER_INPUT;
    desc.BufferCount = 2;
    desc.OutputWindow = static_cast<HWND>(head.deviceWindow);
    desc.Windowed = !head.fullscreen;
    return desc;
}

void CreateSwapChains10(IDXGIFactory* factory, ID3D10Device* d, const DeviceContext& c,
                        std::vector<IDXGISwapChain*>& chains) { // 0xbb0153..0xbb020f
    for (const auto& head : c.heads) {
        DXGI_SWAP_CHAIN_DESC desc{};
        if (head.deviceWindow) desc = SwapChainDesc10(head);
        IDXGISwapChain* chain = nullptr;
        factory->CreateSwapChain(d,&desc,&chain);
        try {
            chains.push_back(chain);
        } catch (...) {
            if (chain) chain->Release();
            throw;
        }
    }
}

} // namespace gpg::gal
