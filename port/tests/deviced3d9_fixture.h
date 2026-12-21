#pragma once
#include "devcaps9_fixture.h"

using Driver9 = IDirect3DDevice9;
using Surface9 = IDirect3DSurface9;
using Layout9 = IDirect3DVertexDeclaration9;
using Event9 = IDirect3DQuery9;
static IDirect3DSurface9Vtbl sv{};
static Surface9 surfaces[4];
static IDirect3DVertexDeclaration9Vtbl lv{};
static Layout9 layouts[38];
static IDirect3DQuery9Vtbl qv{};
static Event9 eventQuery{&qv};
static U primary, heads, made, attempt, scenario, stateHash, stateCount;
static DWORD WINAPI Thread() { return seed|1; }

static IDirect3D9* WINAPI Open9(UINT version) {
    std::printf("open%u ",version);
    attempt=0;
    return scenario==1 ? nullptr : &api;
}
static UINT STDMETHODCALLTYPE Count9(IDirect3D9* a) {
    Check(a==&api);
    return 2;
}
static HRESULT STDMETHODCALLTYPE Identify9(IDirect3D9* a,UINT i,DWORD flags,D3DADAPTER_IDENTIFIER9* desc) {
    auto hr=Identifier(a,i,flags,desc);
    if (scenario==3 || scenario==4 || scenario==6 || scenario==7 || scenario==8) {
        if (scenario!=7) desc->VendorId=0x8086;
        constexpr U ids[]{0x2982,0x29a2,0x2a02};
        desc->DeviceId=scenario==8 ? 0x2983 : ids[seed%3];
    }
    const bool perf=scenario==11 || (i!=primary && (scenario==5 || scenario==6));
    std::strcpy(desc->Description,perf ? "NVIDIA NVPerfHUD device" : "nvperfHUD");
    return hr;
}
static UINT STDMETHODCALLTYPE ModeCount9(IDirect3D9* a,UINT i,D3DFORMAT f) {
    Check(a==&api && f==D3DFMT_X8R8G8B8);
    return Hash(i)%3;
}
static HRESULT STDMETHODCALLTYPE Mode9(IDirect3D9* a,UINT i,D3DFORMAT f,UINT m,D3DDISPLAYMODE* out) {
    Check(a==&api && f==D3DFMT_X8R8G8B8);
    *out={Hash(i),Hash(m),60,f};
    return Hash(m)%17 ? S_OK : E_FAIL;
}
static void Parameters9(D3DPRESENT_PARAMETERS* p) {
    for (U i=0;i<heads;++i,++p) {
        Word(p->BackBufferWidth); Word(p->BackBufferHeight); Word(p->BackBufferFormat);
        Word(p->BackBufferCount); Word(p->MultiSampleType); Word(p->MultiSampleQuality);
        Word(p->SwapEffect); Word(Pointer(p->hDeviceWindow)); Word(p->Windowed);
        Word(p->EnableAutoDepthStencil); Word(p->AutoDepthStencilFormat); Word(p->Flags);
        Word(p->FullScreen_RefreshRateInHz); Word(p->PresentationInterval);
    }
    std::puts("");
}
static HRESULT STDMETHODCALLTYPE Create9(IDirect3D9* a,UINT i,D3DDEVTYPE type,HWND focus,DWORD flags,
                                         D3DPRESENT_PARAMETERS* p,Driver9** out) {
    Check(a==&api);
    std::printf("create%u,%u,%x,%lx ",i,U(type),Pointer(focus),flags);
    Parameters9(p);
    if (scenario==2 || scenario==4 || scenario==7 || scenario==8 ||
        ((scenario==3 || scenario==6) && attempt++==0)) {
        p->BackBufferCount=2; // The retry receives the same driver-mutated array.
        return D3DERR_INVALIDCALL;
    }
    *out=&device;
    return seed&2 ? S_FALSE : S_OK;
}
static HRESULT STDMETHODCALLTYPE Reset9(Driver9* d,D3DPRESENT_PARAMETERS* p) {
    Check(d==&device);
    std::printf("reset ");
    Parameters9(p);
    return seed&4 ? D3DERR_DEVICELOST : S_OK;
}
static ULONG STDMETHODCALLTYPE DropApi9(IDirect3D9* p) { Check(p==&api); std::putchar('a'); return 0; }
static ULONG STDMETHODCALLTYPE DropDevice9(Driver9* d) { Check(d==&device); std::putchar('d'); return 0; }
static HRESULT STDMETHODCALLTYPE Test9(Driver9* d) {
    Check(d==&device);
    return seed%3==0 ? D3DERR_DEVICENOTRESET : (seed%3==1 ? S_OK : D3DERR_DEVICELOST);
}

static HRESULT Record9(Driver9* d,U a,U b,U c) {
    Check(d==&device);
    stateHash=((stateHash*31+a)*31+b)*31+c;
    ++stateCount;
    return S_OK;
}
static HRESULT STDMETHODCALLTYPE Render9(Driver9* d,D3DRENDERSTATETYPE t,DWORD v) {
    if (t==D3DRS_POINTSIZE && v==MAKEFOURCC('I','N','S','T')) return State(d,t,v);
    return Record9(d,0,t,v);
}
static HRESULT STDMETHODCALLTYPE Stage9(Driver9* d,DWORD i,D3DTEXTURESTAGESTATETYPE t,DWORD v) {
    return Record9(d,0x100+i,t,v);
}
static HRESULT STDMETHODCALLTYPE Sampler9(Driver9* d,DWORD i,D3DSAMPLERSTATETYPE t,DWORD v) {
    return Record9(d,0x200+i,t,v);
}
static HRESULT STDMETHODCALLTYPE Texture9(Driver9* d,DWORD i,IDirect3DBaseTexture9* t) {
    Check(!t && d==&device);
    std::printf("t%lu",i);
    return S_OK;
}
static void TraceState() {
    Word(stateHash); Word(stateCount);
    stateHash=stateCount=0;
}
static HRESULT STDMETHODCALLTYPE Query9(Driver9* d,D3DQUERYTYPE t,Event9** out) {
    Check(d==&device);
    std::printf("q%u ",U(t));
    TraceState();
    if (scenario==10) return E_FAIL;
    *out=&eventQuery;
    return S_OK;
}
static ULONG STDMETHODCALLTYPE Drop9(Event9* p) { Check(p==&eventQuery); std::putchar('q'); return 0; }
static HRESULT STDMETHODCALLTYPE Issue9(Event9* p,DWORD f) {
    Check(p==&eventQuery); std::printf("i%lu",f); return S_OK;
}
static HRESULT STDMETHODCALLTYPE Poll9(Event9* p,void* data,DWORD n,DWORD f) {
    Check(p==&eventQuery && !data && !n); std::printf("j%lu",f); return S_OK;
}
static HRESULT STDMETHODCALLTYPE Declare9(Driver9* d,const D3DVERTEXELEMENT9* decl,Layout9** out) {
    Check(d==&device && decl && made<38);
    std::printf("l%u",made);
    *out=&layouts[made++];
    return S_OK;
}
static ULONG STDMETHODCALLTYPE DropLayout9(Layout9* l) { std::printf("u%u",U(l-layouts)); return 0; }
static HRESULT STDMETHODCALLTYPE SetLayout9(Driver9* d,Layout9* l) {
    Check(d==&device); std::printf("L%u",U(l-layouts)); return S_OK;
}
static HRESULT STDMETHODCALLTYPE Indices9(Driver9* d,IDirect3DIndexBuffer9* b) {
    Check(d==&device && !b); std::putchar('X'); return S_OK;
}
static HRESULT STDMETHODCALLTYPE Stream9(Driver9* d,UINT i,IDirect3DVertexBuffer9* b,UINT offset,UINT stride) {
    Check(d==&device && !b && !offset && !stride); std::printf("Y%u",i); return S_OK;
}

static HRESULT STDMETHODCALLTYPE Back9(Driver9* d,UINT i,UINT n,D3DBACKBUFFER_TYPE t,Surface9** out) {
    Check(d==&device && i<heads && !n && !t);
    std::printf("b%u",i);
    *out=surfaces+i;
    return S_OK;
}
static HRESULT STDMETHODCALLTYPE Describe9(Surface9* s,D3DSURFACE_DESC* desc) {
    *desc={};
    desc->Width=800+U(s-surfaces);
    desc->Height=600;
    desc->Format=D3DFMT_A8R8G8B8;
    return S_OK;
}
static HRESULT STDMETHODCALLTYPE Depth9(Driver9* d,UINT width,UINT height,D3DFORMAT format,D3DMULTISAMPLE_TYPE,
                                        DWORD,BOOL,Surface9** out,HANDLE*) {
    Check(d==&device && height==600 && format==D3DFMT_D24S8 && width-800<heads);
    *out=surfaces+2+(width-800);
    return S_OK;
}
static ULONG STDMETHODCALLTYPE DropSurface9(Surface9* s) { std::printf("s%u",U(s-surfaces)); return 0; }
static HRESULT STDMETHODCALLTYPE SetColor9(Driver9* d,DWORD i,Surface9* s) {
    Check(d==&device); std::printf("T%lu,%d ",i,s ? int(s-surfaces) : -1); return S_OK;
}
static HRESULT STDMETHODCALLTYPE SetDepth9(Driver9* d,Surface9* s) {
    Check(d==&device); std::printf("Z%d",s ? int(s-surfaces) : -1); return S_OK;
}
static HRESULT STDMETHODCALLTYPE Clear9(Driver9* d,DWORD n,const D3DRECT* rects,DWORD flags,D3DCOLOR,float,DWORD) {
    Check(d==&device && !n && !rects); std::printf("c%lx",flags); return S_OK;
}
static HRESULT STDMETHODCALLTYPE Present9(Driver9* d,const RECT* from,const RECT* to,HWND w,const RGNDATA* dirty) {
    Check(d==&device && !from && !to && !w && !dirty); std::putchar('p'); return S_OK;
}
static HRESULT STDMETHODCALLTYPE Begin9(Driver9* d) { Check(d==&device); std::putchar('B'); return S_OK; }
static HRESULT STDMETHODCALLTYPE End9(Driver9* d) { Check(d==&device); std::putchar('E'); return S_OK; }

static void SetupDevice9() {
    av.GetAdapterCount=Count9; av.GetAdapterIdentifier=Identify9;
    av.GetAdapterModeCount=ModeCount9; av.EnumAdapterModes=Mode9;
    av.CheckDeviceFormat=Format; av.CheckDeviceMultiSampleType=SampleType;
    av.CreateDevice=Create9; av.Release=DropApi9;
    dv.GetDeviceCaps=Caps; dv.Reset=Reset9; dv.Release=DropDevice9; dv.TestCooperativeLevel=Test9;
    dv.SetRenderState=Render9; dv.SetTextureStageState=Stage9; dv.SetSamplerState=Sampler9;
    dv.SetTexture=Texture9; dv.CreateQuery=Query9;
    qv.Release=Drop9; qv.Issue=Issue9; qv.GetData=Poll9;
    dv.CreateVertexDeclaration=Declare9; dv.SetVertexDeclaration=SetLayout9;
    lv.Release=DropLayout9;
    for (auto& l : layouts) l.lpVtbl=&lv;
    dv.SetIndices=Indices9; dv.SetStreamSource=Stream9;
    dv.GetBackBuffer=Back9; dv.CreateDepthStencilSurface=Depth9;
    sv.GetDesc=Describe9; sv.Release=DropSurface9;
    for (auto& s : surfaces) s.lpVtbl=&sv;
    dv.SetRenderTarget=SetColor9; dv.SetDepthStencilSurface=SetDepth9;
    dv.Clear=Clear9; dv.Present=Present9; dv.BeginScene=Begin9; dv.EndScene=End9;
}

template<class Apply>
int ExerciseDevice9(int n,Apply apply) {
    SetupDevice9();
    floats::Random rng{0xb9b690};
    for (int i=0;i<n;++i) {
        seed=rng.Next(); step=U(i); scenario=step%12;
        formatCalls=sampleCalls=made=0;
        DeviceContext initial(DeviceContext::D3D9), replacement(DeviceContext::D3D9);
        for (auto* c : {&initial,&replacement}) {
            c->vsync=rng.Next()&1; c->option08=rng.Next()&1;
            c->adapter=rng.Next()&1;
            for (U j=0,count=1+(rng.Next()&1);j<count;++j) {
                Head h(reinterpret_cast<void*>(uintptr_t(rng.Next())),reinterpret_cast<void*>(uintptr_t(rng.Next())),
                       rng.Next()&1,DisplayMode{rng.Next(),rng.Next(),rng.Next()});
                h.sampleType=rng.Next()%17; h.sampleQuality=rng.Next();
                h.adapterName="Requested adapter "+std::to_string(j);
                c->AddHead(h);
            }
        }
        primary=initial.adapter;
        heads=initial.HeadCount();
        std::printf("\n%u ",step);
        apply(initial,replacement);
        TraceState();
    }
    return 0;
}
