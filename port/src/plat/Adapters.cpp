#include "gpg/Adapters.h"
#include <utility>

namespace gpg::gal {

AdapterD3D9::AdapterD3D9(const D3DADAPTER_IDENTIFIER9& id)
    : vendorId(id.VendorId), deviceId(id.DeviceId),
      driver(id.Driver), deviceName(id.DeviceName), description(id.Description) {}

// 0xb9db10. Enumeration appends, and continues after recording errors.
void EnumerateAdapters9(IDirect3D9* d, Adapters9& adapters, Diagnostics& messages) {
    constexpr auto error = "<LOC GAL0001>Unable to enumerate video adapters.";
    const unsigned total = d->GetAdapterCount();
    for (unsigned i=0; i<total; ++i) {
        D3DADAPTER_IDENTIFIER9 id{};
        if (FAILED(d->GetAdapterIdentifier(i,0,&id))) messages.emplace_back(error);
        AdapterD3D9 a(id);
        const unsigned count = d->GetAdapterModeCount(i,D3DFMT_X8R8G8B8);
        for (unsigned j=0; j<count; ++j) {
            D3DDISPLAYMODE m{};
            if (FAILED(d->EnumAdapterModes(i,D3DFMT_X8R8G8B8,j,&m))) messages.emplace_back(error);
            a.modes.push_back({m.Width,m.Height,m.RefreshRate});
        }
        adapters.push_back(std::move(a));
    }
}

// 0xb9de50
void ValidateHeads9(const DeviceContext& c, const Adapters9& adapters, Diagnostics& messages) {
    if (c.heads.size() > adapters.size())
        messages.emplace_back("<LOC GAL0002>Requested display count exceeds those available.");
    if (c.heads.size() > 1 && c.adapter)
        messages.emplace_back("<LOC GAL0003>Primary display adapter index must be 0 in dual-head.");
}

// 0xb9bc80. Clear even for a missing adapter.
void GetDisplayModes9(const Adapters9& adapters, unsigned i, std::vector<DisplayMode>& out) {
    out.clear();
    if (i < adapters.size()) out = adapters[i].modes;
}

AdapterD3D10::Output::Output(unsigned i, IDXGIOutput* p) : index(i), output(p), desc{} {
    if (p) p->GetDesc(&desc);
}

AdapterD3D10::AdapterD3D10(IDXGIAdapter* p) : adapter(p) { // 0xbad6a0
    adapter->GetDesc(&desc);
}
AdapterD3D10::AdapterD3D10(AdapterD3D10&& a) noexcept
    : adapter(std::exchange(a.adapter,nullptr)), desc(a.desc), outputs(std::move(a.outputs)) {}
AdapterD3D10& AdapterD3D10::operator=(AdapterD3D10&& a) noexcept {
    if (this != &a) {
        Reset();
        adapter = std::exchange(a.adapter,nullptr);
        desc = a.desc;
        outputs = std::move(a.outputs);
    }
    return *this;
}
AdapterD3D10::~AdapterD3D10() { Reset(); } // 0xbad710, also clean up on a failed enumeration

// 0xbad770. Stop probing formats on NOT_FOUND. Any other first-call
// result still goes through the second call, even for a count of zero.
HRESULT AdapterD3D10::EnumerateOutputs() {
    constexpr DXGI_FORMAT formats[] = {
        DXGI_FORMAT_R16G16B16A16_FLOAT, DXGI_FORMAT_R10G10B10A2_UNORM,
        DXGI_FORMAT_R8G8B8A8_UNORM, DXGI_FORMAT_R8G8B8A8_UNORM_SRGB,
        DXGI_FORMAT_B5G6R5_UNORM, DXGI_FORMAT_B5G5R5A1_UNORM,
        DXGI_FORMAT_B8G8R8A8_UNORM, DXGI_FORMAT_B8G8R8X8_UNORM
    };
    for (unsigned i=0; ; ++i) {
        IDXGIOutput* p = nullptr;
        HRESULT hr = adapter->EnumOutputs(i,&p);
        if (hr == DXGI_ERROR_NOT_FOUND) return S_OK;
        if (FAILED(hr)) return hr;
        try {
            outputs.emplace_back(i,p);
        } catch (...) {
            p->Release();
            throw;
        }
        auto& out = outputs.back();
        for (auto format : formats) {
            UINT count = 0;
            if (p->GetDisplayModeList(format,0,&count,nullptr) == DXGI_ERROR_NOT_FOUND) break;
            // A null array would request another count instead of fetching.
            std::vector<DXGI_MODE_DESC> list(count ? count : 1);
            if (SUCCEEDED(p->GetDisplayModeList(format,0,&count,list.data())) && count <= list.size())
                out.modes.insert(out.modes.end(),list.begin(),list.begin()+count);
        }
    }
}

// 0xbad980. Keep descriptors and mode lists after releasing native handles.
void AdapterD3D10::Reset() {
    for (auto& out : outputs) {
        if (out.output) out.output->Release();
        out.output = nullptr;
    }
    if (adapter) adapter->Release();
    adapter = nullptr;
}

// 0xbb2610. A failed output scan skips only the current adapter.
void EnumerateAdapters10(IDXGIFactory* factory, Adapters10& adapters) {
    for (unsigned i=0; ; ++i) {
        IDXGIAdapter* p = nullptr;
        if (FAILED(factory->EnumAdapters(i,&p))) return;
        AdapterD3D10 adapter(p);
        if (SUCCEEDED(adapter.EnumerateOutputs())) adapters.push_back(std::move(adapter));
    }
}

} // namespace gpg::gal
