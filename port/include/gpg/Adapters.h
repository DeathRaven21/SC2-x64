#pragma once
#include "Display.h"
#include <windows.h>
#include <d3d9.h>
#include <dxgi.h>

namespace gpg::gal {

using Diagnostics = std::vector<std::string>;

struct AdapterD3D9 {
    uint32_t vendorId = 0, deviceId = 0;
    std::string driver, deviceName, description;
    std::vector<DisplayMode> modes;
    AdapterD3D9() = default;                                        // 0xb9a170
    explicit AdapterD3D9(const D3DADAPTER_IDENTIFIER9& id);         // 0xb9a1f0
};

using Adapters9 = std::vector<AdapterD3D9>;
void EnumerateAdapters9(IDirect3D9*, Adapters9&, Diagnostics&);
void ValidateHeads9(const DeviceContext&, const Adapters9&, Diagnostics&);
void GetDisplayModes9(const Adapters9&, unsigned index, std::vector<DisplayMode>&);

struct AdapterD3D10 {
    struct Output {
        unsigned index;
        IDXGIOutput* output;
        DXGI_OUTPUT_DESC desc;
        std::vector<DXGI_MODE_DESC> modes;
        Output(unsigned, IDXGIOutput*);                            // 0xbad5a0
    };

    IDXGIAdapter* adapter;
    DXGI_ADAPTER_DESC desc{};
    std::vector<Output> outputs;

    explicit AdapterD3D10(IDXGIAdapter*); // adopts EnumAdapters reference
    AdapterD3D10(const AdapterD3D10&) = delete;
    AdapterD3D10& operator=(const AdapterD3D10&) = delete;
    AdapterD3D10(AdapterD3D10&&) noexcept;
    AdapterD3D10& operator=(AdapterD3D10&&) noexcept;
    ~AdapterD3D10();
    HRESULT EnumerateOutputs();
    void Reset();
};
using Adapters10 = std::vector<AdapterD3D10>;
void EnumerateAdapters10(IDXGIFactory*, Adapters10&);
// 0xbb05c0. D3D10 leaves the caller's array unchanged.
inline void GetDisplayModes10(const Adapters10&, unsigned, std::vector<DisplayMode>&) {}

} // namespace gpg::gal
