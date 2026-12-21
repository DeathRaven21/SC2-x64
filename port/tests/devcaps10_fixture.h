#pragma once
#define CINTERFACE
#include "../include/gpg/DeviceCaps10.h"
#include "display_fixture.h"

static constexpr U limit=4;
static IDXGIAdapterVtbl av{};
static IDXGIAdapter adapters[limit];
static IDXGIFactoryVtbl fv{};
static IDXGIFactory factory{&fv};
static ID3D10DeviceVtbl dv{};
static ID3D10Device device{&dv};
static IDXGISwapChain chains[limit];
static U seed, formatCalls, qualityCalls, deviceIndex, swapIndex, caseIndex;
static bool recording;
static void Check(bool ok) { if (!ok) std::abort(); }
static U Hash(U x) { return (seed+x*173u)*2654435761u; }

static HRESULT STDMETHODCALLTYPE Describe(IDXGIAdapter* p,DXGI_ADAPTER_DESC* desc) {
    U i=U(p-adapters);
    Check(i<limit);
    *desc={};
    if (recording) {
        deviceIndex=i;
        std::printf("A%u ",i);
        desc->VendorId=((caseIndex+i)%3==1) ? 0x1002 : 0x10de;
    }
    return (seed&1) ? S_OK : S_FALSE;
}
static ULONG STDMETHODCALLTYPE Drop(IDXGIAdapter*) { return 0; }
static HRESULT STDMETHODCALLTYPE Support(ID3D10Device* d,DXGI_FORMAT f,UINT* support) {
    Check(d==&device && !*support);
    std::printf("F%u ",U(f));
    U x=Hash(formatCalls++);
    *support=(caseIndex%5==0) ? ~0u : x;
    return (x%7==0) ? S_FALSE : (x%4==0 ? E_FAIL : S_OK);
}
static HRESULT STDMETHODCALLTYPE Quality(ID3D10Device* d,DXGI_FORMAT f,UINT n,UINT* levels) {
    Check(d==&device && f==DXGI_FORMAT_R8G8B8A8_UNORM);
    std::printf("M%u ",n);
    U x=Hash(n+17*deviceIndex+qualityCalls++);
    const U cases[]{0,1,4,5,8,9,16,17,24,0x80000000u,~0u};
    *levels=cases[x%11];
    return x%13==0 ? E_FAIL : (x%5==0 ? S_FALSE : S_OK);
}
static void DumpChain(const DXGI_SWAP_CHAIN_DESC& s) {
    floats::Print(s.BufferDesc);
    floats::Print(s.SampleDesc);
    Word(s.BufferUsage); Word(s.BufferCount); Word(Pointer(s.OutputWindow));
    Word(s.Windowed); Word(U(s.SwapEffect)); Word(s.Flags);
}
static HRESULT STDMETHODCALLTYPE Swap(IDXGIFactory* p,IUnknown* d,DXGI_SWAP_CHAIN_DESC* desc,IDXGISwapChain** out) {
    Check(p==&factory && (void*)d==&device && !*out && swapIndex<limit);
    DumpChain(*desc);
    U i=swapIndex++;
    if (Hash(i)%4==0) return E_FAIL;
    *out=chains+i;
    return Hash(i)%3 ? S_OK : E_FAIL;
}
static void DumpChainHandle(IDXGISwapChain* p) { std::printf("C%d ",p ? int(p-chains) : -1); }
static std::vector<DXGI_MODE_DESC> Modes(U i) {
    std::vector<DXGI_MODE_DESC> v;
    for (U j=0; j<Hash(i)%7; ++j) {
        DXGI_MODE_DESC m{};
        m.Width=Hash(i+j); m.Height=Hash(j+1);
        m.RefreshRate={Hash(j),j%4}; m.Format=DXGI_FORMAT_R8G8B8A8_UNORM;
        v.push_back(m);
    }
    return v;
}

template<class Apply>
static int Run(int n,Apply apply) {
    av.GetDesc=Describe; av.Release=Drop;
    for (auto& a : adapters) a.lpVtbl=&av;
    dv.CheckFormatSupport=Support; dv.CheckMultisampleQualityLevels=Quality;
    fv.CreateSwapChain=Swap;
    floats::Random rng{0xbb2740};
    for (int i=0; i<n; ++i) {
        seed=rng.Next(); caseIndex=i;
        formatCalls=qualityCalls=deviceIndex=swapIndex=0;
        recording=false;
        DeviceContext c(DeviceContext::D3D10);
        c.option08=seed&1; c.vsync=seed&2; c.supportsFloat16=seed&4; c.adapter=seed%3;
        c.maxPrimitiveCount=rng.Next(); c.maxVertexIndex=rng.Next();
        c.vertexProfile=rng.Next(); c.pixelProfile=rng.Next();
        for (U j=0; j<caseIndex%(limit+1); ++j) {
            Head h(reinterpret_cast<void*>(uintptr_t(Hash(j))),
                   reinterpret_cast<void*>(uintptr_t(Hash(j)%5 ? Hash(j+1) : 0)),
                   Hash(j)&1,DisplayMode{rng.Next(),rng.Next(),rng.Next()});
            h.deviceId=rng.Next(); h.vendorId=rng.Next();
            h.sampleType=rng.Next()%17; h.sampleQuality=rng.Next();
            h.adapterName="Requested adapter "+std::to_string(j);
            h.modes.push_back({2,3,4}); h.samples.push_back({99,99,"A custom sample description"});
            h.targetFormats={9,7}; h.textureFormats={6,5,4}; h.depthFormats={3,2};
            c.AddHead(h);
        }
        apply(c);
        Check(formatCalls==29*c.heads.size() && swapIndex==c.heads.size());
        std::putchar('\n');
    }
    return 0;
}
