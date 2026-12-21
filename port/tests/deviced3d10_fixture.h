#pragma once
#include "headoutputs_fixture.h"
#include "builtin10_fixture.h"
#include "display_fixture.h"
#include "../include/gpg/PipelineState.h"
#include <cstddef>
namespace pipe10 {
#include "pipeline10_fixture.h"
}

// The real device constructor, all factory calls, both shaders, the pipeline,
// the output list and shutdown run in the same order on the two ABIs.
namespace device10 {
static IDXGIFactoryVtbl fv{};
static IDXGIFactory factory{&fv};
static IDXGIAdapterVtbl av{};
static IDXGIAdapter adapters[limit];
static IDXGIOutputVtbl ov{};
static IDXGIOutput outputs[limit];
static U heads, swaps, scenario, error;
static HCURSOR WINAPI Cursor(HCURSOR previous) {
    Check(!previous); std::putchar('C'); return nullptr;
}
static HRESULT WINAPI Factory(REFIID id,void** out) {
    const GUID expected{0x7b7166ec,0x21c7,0x44ae,{0xb2,0x1a,0xc9,0xae,0x32,0x1a,0xe3,0x69}};
    Check(!std::memcmp(&id,&expected,sizeof id) && !*out);
    std::putchar('F');
    if (error==1) return E_FAIL;
    *out=&factory;
    return S_OK;
}
static HRESULT STDMETHODCALLTYPE EnumAdapters(IDXGIFactory* f,UINT i,IDXGIAdapter** out) {
    Check(f==&factory);
    std::printf("a%u",i);
    if (i==heads) return DXGI_ERROR_NOT_FOUND;
    *out=adapters+i;
    return S_OK;
}
static HRESULT STDMETHODCALLTYPE AdapterDesc(IDXGIAdapter* a,DXGI_ADAPTER_DESC* desc) {
    *desc={};
    desc->VendorId=0x10de;
    desc->DeviceId=UINT(a-adapters);
    std::printf("A%u",desc->DeviceId);
    return S_OK;
}
static HRESULT STDMETHODCALLTYPE EnumOutputs(IDXGIAdapter* a,UINT i,IDXGIOutput** out) {
    Check(i<=1);
    std::printf("o%u",i);
    if (i) return DXGI_ERROR_NOT_FOUND;
    *out=outputs+(a-adapters);
    return S_OK;
}
static HRESULT STDMETHODCALLTYPE OutputDesc(IDXGIOutput* o,DXGI_OUTPUT_DESC* desc) {
    *desc={};
    std::printf("O%u",U(o-outputs));
    return S_OK;
}
static HRESULT STDMETHODCALLTYPE Modes(IDXGIOutput* o,DXGI_FORMAT f,UINT flags,UINT* n,DXGI_MODE_DESC* out) {
    Check(!flags);
    if (f!=DXGI_FORMAT_R16G16B16A16_FLOAT) return DXGI_ERROR_NOT_FOUND;
    *n=1;
    if (out) *out={width+U(o-outputs),height,{60000,1001},f,{},{}};
    return S_OK;
}
static HRESULT WINAPI MakeDevice(IDXGIAdapter* a,D3D10_DRIVER_TYPE type,HMODULE mod,UINT flags,UINT sdk,ID3D10Device** out) {
    Check(a==adapters && type==D3D10_DRIVER_TYPE_HARDWARE && !mod && !flags && sdk==29 && !*out);
    std::putchar('D');
    if (error==2) return E_FAIL;
    *out=&d10;
    return S_OK;
}
static HRESULT STDMETHODCALLTYPE Swap(IDXGIFactory* f,IUnknown* d,DXGI_SWAP_CHAIN_DESC* desc,IDXGISwapChain** out) {
    Check(f==&factory && (void*)d==&d10 && !*out && swaps<heads);
    floats::Print(desc->BufferDesc); floats::Print(desc->SampleDesc);
    std::printf("S%u %u %u %u %u %u ",desc->BufferUsage,desc->BufferCount,Pointer(desc->OutputWindow),
                U(desc->Windowed),U(desc->SwapEffect),desc->Flags);
    *out=chains+swaps++;
    return S_OK;
}
static HRESULT STDMETHODCALLTYPE Support(ID3D10Device* d,DXGI_FORMAT f,UINT* flags) {
    Check(d==&d10);
    *flags=(U(f)+width)*0x8753u;
    return ((U(f)^height)&4) ? S_OK : E_FAIL;
}
static HRESULT STDMETHODCALLTYPE Samples(ID3D10Device* d,DXGI_FORMAT f,UINT n,UINT* levels) {
    Check(d==&d10 && f==DXGI_FORMAT_R8G8B8A8_UNORM);
    *levels=(quality+n)&31;
    return ((n^height)&2) ? S_OK : E_FAIL;
}
static HRESULT STDMETHODCALLTYPE Present(IDXGISwapChain* c,UINT sync,UINT flags) {
    Check(!sync && !flags);
    std::printf("P%u",U(c-chains));
    return result;
}
static ULONG STDMETHODCALLTYPE DropFactory(IDXGIFactory* f) { Check(f==&factory); std::putchar('f'); return 0; }
static ULONG STDMETHODCALLTYPE DropAdapter(IDXGIAdapter* a) { std::printf("a%u",U(a-adapters)); return 0; }
static ULONG STDMETHODCALLTYPE DropOutput(IDXGIOutput* o) { std::printf("o%u",U(o-outputs)); return 0; }
static ULONG STDMETHODCALLTYPE DropSwap(IDXGISwapChain* c) { std::printf("w%u",U(c-chains)); return 0; }
static ULONG STDMETHODCALLTYPE DropDevice(ID3D10Device* d) {
    if (pipe10::refs) return pipe10::Release(d);
    Check(d==&d10); std::putchar('d'); return 0;
}
static HRESULT WINAPI Compile(const void* src,size_t size,const char* name,const D3D10_SHADER_MACRO* macros,
        ID3D10Include* inc,UINT opts,UINT fx,ID3D10Device* d,ID3D10EffectPool* pool,ID3DX10ThreadPump* thread,
        ID3D10Effect** out,ID3D10Blob** errors) {
    if (error==3) { std::putchar('!'); return E_FAIL; }
    return builtin10::Compile(src,size,name,macros,inc,opts,fx,d,pool,thread,out,errors);
}
static FARPROC WINAPI Lookup(HMODULE module,const char* name) {
    auto fn=builtin10::Lookup(module,name);
    if (!std::strcmp(name,"D3D10CreateDevice")) return reinterpret_cast<FARPROC>(reinterpret_cast<void*>(MakeDevice));
    if (!std::strcmp(name,"CreateDXGIFactory")) return reinterpret_cast<FARPROC>(reinterpret_cast<void*>(Factory));
    if (!std::strcmp(name,"D3DX10CreateEffectFromMemory")) return reinterpret_cast<FARPROC>(reinterpret_cast<void*>(Compile));
    return fn;
}
static BOOL WINAPI Unload(HMODULE module) {
    // The old destructor repeats FreeLibrary(NULL) after an earlier failure.
    return module ? builtin10::Unload(module) : FALSE;
}
static void Setup() {
    builtin10::Setup(); pipe10::Setup();
    builtin10::active=pipe10::active=&d10;
    v10=pipe10::table;
    v10.CreateBuffer=builtin10::Buffer;
    v10.CreateInputLayout=builtin10::Layout;
    v10.Release=DropDevice;
    v10.CheckFormatSupport=Support;
    v10.CheckMultisampleQualityLevels=Samples;
    fv.Release=DropFactory; fv.EnumAdapters=EnumAdapters; fv.CreateSwapChain=Swap;
    av.Release=DropAdapter; av.GetDesc=AdapterDesc; av.EnumOutputs=EnumOutputs;
    ov.Release=DropOutput; ov.GetDesc=OutputDesc; ov.GetDisplayModeList=Modes;
    chainV.Release=DropSwap; chainV.Present=Present;
    for (auto& a : adapters) a.lpVtbl=&av;
    for (auto& o : outputs) o.lpVtbl=&ov;
}
template<class F>
static int Run(int n,F apply) {
    Setup();
    return RunOutputs(n,[&](U count) {
        heads=count; swaps=0;
        error=scenario%11;
        if (error>3) error=0;
        pipe10::missing=(scenario/4)%128;
        pipe10::calls=builtin10::shaderIndex=builtin10::sequence=0;
        DeviceContext c(DeviceContext::D3D10);
        c.adapter=width%7;
        for (U i=0;i<count;++i) {
            auto window=reinterpret_cast<void*>(uintptr_t((scenario+i)%5 ? width+i : 0));
            Head h(nullptr,window,(height+i)&1,{width+i,height-i,quality});
            h.adapterName="Test adapter "+std::to_string(i);
            h.deviceId=width;
            h.depthFormats.push_back(5+i);
            c.AddHead(h);
        }
        apply(c);
        Check(!pipe10::refs && swaps==(error==1||error==2 ? 0 : heads));
        ++scenario;
    });
}
} // namespace device10
