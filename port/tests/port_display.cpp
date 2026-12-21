#include "display_fixture.h"
#include "gpg/DisplayD3D9.h"
static void DumpPresent(const D3DPRESENT_PARAMETERS& p) {
    Word(p.BackBufferWidth); Word(p.BackBufferHeight); Word(p.BackBufferFormat); Word(p.BackBufferCount);
    Word(p.MultiSampleType); Word(p.MultiSampleQuality); Word(p.SwapEffect); Word(Pointer(p.hDeviceWindow));
    Word(p.Windowed); Word(p.EnableAutoDepthStencil); Word(p.AutoDepthStencilFormat); Word(p.Flags);
    Word(p.FullScreen_RefreshRateInHz); Word(p.PresentationInterval);
    std::puts("");
}
static void Check(const DeviceContext& input, unsigned key) {
    DeviceContext c(input.api), copy;
    DumpContext(c);
    c.option08 = input.option08; c.adapter = input.adapter; c.vsync = input.vsync;
    c.supportsInstancing = input.supportsInstancing; c.supportsFloat16 = input.supportsFloat16;
    c.vertexProfile = input.vertexProfile; c.pixelProfile = input.pixelProfile;
    c.maxPrimitiveCount = input.maxPrimitiveCount; c.maxVertexIndex = input.maxVertexIndex;
    Head a;
    DumpHead(a);
    for (const auto& h : input.heads) {
        Head b(h.focusWindow,h.deviceWindow,h.fullscreen,h.mode);
        DumpHead(b);
        a = h;
        c.AddHead(a);
        if (c.HeadCount() == 2) copy = c;
    }
    copy = c;
    DumpContext(copy);
    const auto all = PresentParameters(copy);
    for (unsigned i = 0; i < c.HeadCount(); ++i) {
        const auto& h = c.GetHead(i);
        if (&h != &static_cast<const DeviceContext&>(c).GetHead(i)) std::abort();
        std::printf("%d%d%d ",h.SupportsTarget10(),h.SupportsTexture12(),h.SupportsDepth(key));
        DumpPresent(PresentParameters(c,i));
        DumpPresent(all[i]);
    }
    c = DeviceContext();
    DumpContext(c);
}
#include "display_script.inc"
int main(int argc, char** argv) {
    DeviceContext c;
    auto a = reinterpret_cast<void*>(uintptr_t(0x100000008ULL));
    auto b = reinterpret_cast<void*>(uintptr_t(0x200000010ULL));
    c.AddHead(Head(a,b,true,{1920,1080,60}));
    c.AddHead(Head(a,b,true,{2560,1440,60}));
    auto params = PresentParameters(c);
    if (params[0].hDeviceWindow != a || params[1].hDeviceWindow != b) return 3;
    return Run(argc > 1 ? std::atoi(argv[1]) : 3000);
}
