#pragma once
#define CINTERFACE
#include "../include/gpg/DeviceCaps9.h"
#include "display_fixture.h"

static IDirect3D9Vtbl av{};
static IDirect3D9 api{&av};
static IDirect3DDevice9Vtbl dv{};
static IDirect3DDevice9 device{&dv};
static bool recording=true;
static U seed, step, formatCalls, sampleCalls;
static U Hash(U x) { return (seed+x*173u)*2654435761u; }
static void Check(bool ok) { if (!ok) std::abort(); }

static HRESULT STDMETHODCALLTYPE Format(IDirect3D9* a,UINT adapter,D3DDEVTYPE type,D3DFORMAT format,
                                        DWORD usage,D3DRESOURCETYPE resource,D3DFORMAT check) {
    Check(a==&api && type==D3DDEVTYPE_HAL && format==D3DFMT_X8R8G8B8);
    std::printf("F%u,%lx,%u,%x ",adapter,usage,U(resource),U(check));
    if (resource==D3DRTYPE_SURFACE) {
        Check(U(check)==MAKEFOURCC('I','N','S','T'));
        switch ((step/3)%3) {
            case 0: return S_OK;
            case 1: return S_FALSE;
            default: return E_FAIL;
        }
    }
    U n=Hash(formatCalls++);
    return n%7==0 ? S_FALSE : (n%4==0 ? E_FAIL : S_OK);
}
static HRESULT STDMETHODCALLTYPE Identifier(IDirect3D9* a,UINT adapter,DWORD flags,D3DADAPTER_IDENTIFIER9* out) {
    Check(a==&api && !flags);
    std::printf("I%u ",adapter);
    *out={};
    out->VendorId=(seed&2) ? 0x10de : 0x1002;
    return seed%7==0 ? E_FAIL : S_OK;
}
static HRESULT STDMETHODCALLTYPE SampleType(IDirect3D9* a,UINT adapter,D3DDEVTYPE type,D3DFORMAT f,BOOL windowed,
                                           D3DMULTISAMPLE_TYPE ms,DWORD* levels) {
    Check(a==&api && type==D3DDEVTYPE_HAL && f==D3DFMT_A8R8G8B8);
    std::printf("M%u,%d,%u,%d ",adapter,windowed,U(ms),levels!=nullptr);
    U n=Hash(sampleCalls++);
    if (levels) {
        constexpr U counts[]{0,1,2,3,4,5,0x80000000u,~0u};
        *levels=counts[n%8];
    }
    return n%9==0 ? E_FAIL : (n%5==0 ? S_FALSE : S_OK);
}
static HRESULT STDMETHODCALLTYPE Caps(IDirect3DDevice9* d,D3DCAPS9* out) {
    Check(d==&device);
    if (recording) std::putchar('C');
    *out={};
    out->VertexShaderVersion=step%3 ? D3DVS_VERSION(2,0) : D3DVS_VERSION(3,0);
    out->PixelShaderVersion=step%2 ? D3DPS_VERSION(3,0) : D3DPS_VERSION(1,4);
    out->MaxTextureWidth=seed; out->MaxTextureHeight=~seed;
    out->MaxPrimitiveCount=Hash(1); out->MaxVertexIndex=Hash(2);
    out->DeclTypes=Hash(3);
    return step%11 ? S_OK : E_FAIL;
}
static HRESULT STDMETHODCALLTYPE State(IDirect3DDevice9* d,D3DRENDERSTATETYPE state,DWORD value) {
    Check(d==&device);
    std::printf("R%x,%lx ",U(state),value);
    return (seed&4) ? E_FAIL : S_FALSE;
}
static const char* WINAPI VertexName(IDirect3DDevice9* d) {
    Check(d==&device); if (recording) std::putchar('V');
    constexpr const char* names[]{"vs_3_0","vs_2_a","vs_2_0","vs_1_1","undefined","VS_2_0",""};
    return names[step%7];
}
static const char* WINAPI PixelName(IDirect3DDevice9* d) {
    Check(d==&device); if (recording) std::putchar('P');
    constexpr const char* names[]{"ps_3_0","ps_2_b","ps_2_a","ps_2_0","ps_1_4","ps_1_3",
                                  "ps_1_2","ps_1_1","undefined","Ps_1_4","ps_2"};
    return names[(step/7)%11];
}

template<class Apply>
static int Run(int n,Apply apply) {
    av.CheckDeviceFormat=Format; av.CheckDeviceMultiSampleType=SampleType;
    av.GetAdapterIdentifier=Identifier;
    dv.GetDeviceCaps=Caps; dv.SetRenderState=State;
    floats::Random rng{0xb9ded0};
    for (int i=0;i<n;++i) {
        seed=rng.Next(); step=U(i);
        formatCalls=sampleCalls=0;
        DeviceContext c(DeviceContext::D3D9);
        c.option08=seed&1; c.vsync=seed&2; c.supportsInstancing=seed&4; c.supportsFloat16=seed&8;
        c.adapter=rng.Next()%4;
        c.vertexProfile=rng.Next(); c.pixelProfile=rng.Next();
        c.maxPrimitiveCount=rng.Next(); c.maxVertexIndex=rng.Next();
        Adapters9 list(4);
        for (U j=0; j<list.size(); ++j) {
            auto& a=list[j];
            a.vendorId=Hash(j)%3 ? 0x8086 : 0x10de;
            constexpr U ids[]{0x2982,0x29a2,0x2a02,0x2981,0x2a03};
            a.deviceId=ids[Hash(j)%5];
            for (U k=0;k<Hash(j)%8;++k) a.modes.push_back({rng.Next(),rng.Next(),rng.Next()});
            if (j>=step%5) continue;
            Head h(reinterpret_cast<void*>(uintptr_t(Hash(j))),reinterpret_cast<void*>(uintptr_t(Hash(j+1))),
                   Hash(j)&1,DisplayMode{rng.Next(),rng.Next(),rng.Next()});
            h.sampleType=rng.Next()%17; h.sampleQuality=rng.Next();
            h.adapterName="Requested adapter "+std::to_string(j);
            h.modes.push_back({2,3,4});
            h.samples.push_back({6,1,"Long requested sample name"});
            h.textureFormats={3,6,4}; h.targetFormats={8,1}; h.depthFormats={9,2};
            c.AddHead(h);
        }
        apply(c,list);
        Check(formatCalls==36*c.heads.size());
    }
    return 0;
}
