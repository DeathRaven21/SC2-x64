#include "../devcaps10_fixture.h"
#include "display_fixture.h"
#include "classic_locale.h"
using namespace display32;

struct Output10 { U index; IDXGIOutput* output; DXGI_OUTPUT_DESC desc; List<DXGI_MODE_DESC> modes; };
struct Adapter10 { U vf; IDXGIAdapter* adapter; DXGI_ADAPTER_DESC desc; List<Output10> outputs; };
static_assert(sizeof(Output10)==0x74 && sizeof(Adapter10)==0x13c);

// Enter the real device initialization loop with preloaded adapter data and
// driver callbacks. Stop at the next step, the effect compiler.
static bool stopped;
static void __cdecl Preloaded() {}
static void __cdecl LeaveDevice() { stopped=true; }
static HRESULT WINAPI Factory(REFIID,void** out) { *out=&factory; return S_OK; }
static HRESULT STDMETHODCALLTYPE EndAdapters(IDXGIFactory* f,UINT i,IDXGIAdapter**) {
    Check(f==&factory && !i); return DXGI_ERROR_NOT_FOUND;
}
static HRESULT WINAPI MakeDevice(IDXGIAdapter* a,U,U,U,U,ID3D10Device** out) {
    Check(a==adapters);
    *out=&device;
    return S_OK;
}
static HRESULT WINAPI Stop(U,U,U,U,U,U,U,U,U,U,U,U) { return E_FAIL; }

static void Apply(const DeviceContext& input) {
    Context32 c{};
    c.Init(input.api);
    c.option08=input.option08; c.adapter=input.adapter; c.vsync=input.vsync;
    c.supportsInstancing=input.supportsInstancing; c.supportsFloat16=input.supportsFloat16;
    c.vertexProfile=input.vertexProfile; c.pixelProfile=input.pixelProfile;
    c.maxPrimitiveCount=input.maxPrimitiveCount; c.maxVertexIndex=input.maxVertexIndex;
    c.heads.Allocate(input.HeadCount());
    for (U i=0;i<c.heads.size();++i) {
        auto& h=c.heads.first[i];
        h.Init(input.heads[i]); h.Extra(input.heads[i]);
        DXGI_SWAP_CHAIN_DESC desc{};
        Call(0xbb3510,{P(&desc),P(&h)});
        DumpChain(desc);
    }

    U dev[0x13c/4]{0x13a79b4};
    auto& result=*reinterpret_cast<Context32*>(dev+0x74/4);
    result.Init(0);
    auto& list=*reinterpret_cast<List<Adapter10>*>(dev+0xa8/4);
    list.Allocate(limit);
    for (U i=0;i<limit;++i) {
        auto& a=list.first[i];
        a.adapter=adapters+i;
        a.outputs.Allocate(2);
        a.outputs.first[0].modes.Set(Modes(i));
        a.outputs.first[1].modes.Set(Modes(i+1));
    }
    dev[0x5c/4]=P(reinterpret_cast<void*>(Factory));
    dev[0x44/4]=P(reinterpret_cast<void*>(MakeDevice));
    dev[0x4c/4]=P(reinterpret_cast<void*>(Stop));
    stopped=false;
    Call(0xbb0090,{},{P(dev),P(&c)});
    Check(stopped && dev[0xd4/4]==P(&device));
    auto& swaps=*reinterpret_cast<List<IDXGISwapChain*>*>(dev+0xb8/4);
    Check(swaps.size()==input.heads.size());
    for (auto* chain : swaps) DumpChainHandle(chain);
    std::free(swaps.first);
    recording=true;
    Call(0xbb2740,{},{P(dev),P(&c)});
    DumpContext(result); DumpContext(c);
    for (auto& a : list) {
        for (auto& o : a.outputs) std::free(o.modes.first);
        std::free(a.outputs.first);
    }
    std::free(list.first);
    result.Destroy(); c.Destroy();
}
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    HookJump(0xbb2580,reinterpret_cast<void*>(Preloaded));
    HookJump(0xbb02c0,reinterpret_cast<void*>(LeaveDevice));
    ClassicLocale32 locale;
    fv.EnumAdapters=EndAdapters;
    return Run(argc>1 ? std::atoi(argv[1]) : 2000,Apply);
}
