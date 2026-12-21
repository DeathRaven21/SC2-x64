#include "gpg/DisplayD3D9.h"

namespace gpg::gal {

// 0xb9f300. The D3D9 device check at 0xb9bc70 is a bare return.
D3DPRESENT_PARAMETERS PresentParameters(const DeviceContext& c, unsigned index) {
    const auto& h = c.GetHead(index);
    D3DPRESENT_PARAMETERS p{};
    if (!h.deviceWindow) return p;
    p.BackBufferWidth = h.mode.width;
    p.BackBufferHeight = h.mode.height;
    p.BackBufferFormat = D3DFMT_A8R8G8B8;
    p.BackBufferCount = 1;
    p.MultiSampleType = D3DMULTISAMPLE_TYPE(h.sampleType);
    p.MultiSampleQuality = h.sampleQuality;
    p.SwapEffect = D3DSWAPEFFECT_DISCARD;
    p.hDeviceWindow = static_cast<HWND>(index == 0 && h.fullscreen ? h.focusWindow : h.deviceWindow);
    p.Windowed = !h.fullscreen;
    p.FullScreen_RefreshRateInHz = h.fullscreen ? h.mode.refresh : 0;
    p.PresentationInterval = index == 0 && c.vsync ? D3DPRESENT_INTERVAL_ONE : D3DPRESENT_INTERVAL_IMMEDIATE;
    return p;
}

// 0xb9f280. Preserve the position of disabled heads in the array.
std::vector<D3DPRESENT_PARAMETERS> PresentParameters(const DeviceContext& c) {
    std::vector<D3DPRESENT_PARAMETERS> out;
    out.reserve(c.HeadCount());
    for (unsigned i = 0; i < c.HeadCount(); ++i) out.push_back(PresentParameters(c,i));
    return out;
}

} // namespace gpg::gal
