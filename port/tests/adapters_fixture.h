#pragma once
#define CINTERFACE
#include "../include/gpg/Adapters.h"
#include "float_fixture.h"

using namespace gpg::gal;
using U = uint32_t;

static IDirect3D9Vtbl dvt{};
static IDirect3D9 d3d{&dvt};
static IDXGIFactoryVtbl fvt{};
static IDXGIFactory factory{&fvt};
static IDXGIAdapterVtbl avt{};
static IDXGIAdapter adapter[4];
static IDXGIOutputVtbl ovt{};
static IDXGIOutput outputs[12];
static U seed, count, invalid, releases, acquired;
static bool closing;
static void Check(bool condition) { if (!condition) std::abort(); }
static U Hash(U i) { return (seed+311u*i)*2654435761u; }

static UINT STDMETHODCALLTYPE AdapterCount(IDirect3D9* d) {
    Check(d==&d3d);
    std::printf("n%u ",count);
    return count;
}
static HRESULT STDMETHODCALLTYPE Identifier(IDirect3D9* d,UINT i,DWORD flags,D3DADAPTER_IDENTIFIER9* id) {
    Check(d==&d3d && i<count && flags==0);
    *id={};
    id->VendorId=Hash(i); id->DeviceId=Hash(i+1);
    std::snprintf(id->Driver,sizeof id->Driver,"drv-%u",i);
    std::snprintf(id->DeviceName,sizeof id->DeviceName,"Device %u with a long name",i);
    std::snprintf(id->Description,sizeof id->Description,"Adapter %u #%u",i,seed);
    std::printf("i%u ",i);
    return Hash(i+8)%9==0 ? E_FAIL : S_OK;
}
static UINT STDMETHODCALLTYPE ModeCount(IDirect3D9* d,UINT i,D3DFORMAT format) {
    Check(d==&d3d && i<count && format==D3DFMT_X8R8G8B8);
    std::printf("m%u ",i);
    return Hash(i+4)%12;
}
static HRESULT STDMETHODCALLTYPE Mode(IDirect3D9* d,UINT i,D3DFORMAT format,UINT j,D3DDISPLAYMODE* out) {
    Check(d==&d3d && i<count && format==D3DFMT_X8R8G8B8);
    *out = {640u+(Hash(i+j)%4)*240u,480u+(Hash(j)%6)*120u,60u+(Hash(i+3*j)%4)*10u,format};
    std::printf("%u ",j);
    return Hash(i+3*j)%11==1 ? E_FAIL : S_OK;
}

static HRESULT STDMETHODCALLTYPE Adapters(IDXGIFactory* f,UINT i,IDXGIAdapter** a) {
    Check(f==&factory);
    std::printf("a%u ",i);
    if (i>=count) return seed&2 ? DXGI_ERROR_NOT_FOUND : E_FAIL;
    *a=&adapter[i];
    acquired |= 1u<<(16+i);
    return S_OK;
}
static ULONG STDMETHODCALLTYPE ReleaseAdapter(IDXGIAdapter* a) {
    U i=U(a-adapter);
    Check(i<count && (acquired&(1u<<(16+i))) && !(releases&(1u<<(16+i))));
    releases |= 1u<<(16+i);
    if (closing) std::printf("A%u ",i);
    return 0;
}
static HRESULT STDMETHODCALLTYPE AdapterDesc(IDXGIAdapter* a,DXGI_ADAPTER_DESC* desc) {
    U i=U(a-adapter);
    std::printf("d%u ",i);
    *desc={};
    desc->Description[0]=WCHAR(L'a'+i);
    desc->VendorId=Hash(i); desc->DeviceId=Hash(i+1);
    desc->DedicatedVideoMemory=Hash(i+2);
    desc->AdapterLuid.LowPart=Hash(i+3);
    return S_OK;
}
static HRESULT STDMETHODCALLTYPE Outputs(IDXGIAdapter* a,UINT j,IDXGIOutput** p) {
    U i=U(a-adapter);
    Check(i<count);
    std::printf("o%u ",j);
    if (j>=Hash(i)%4) return i==invalid ? E_FAIL : DXGI_ERROR_NOT_FOUND;
    *p=&outputs[3*i+j];
    acquired |= 1u<<(3*i+j);
    return S_OK;
}
static HRESULT STDMETHODCALLTYPE OutputDesc(IDXGIOutput* p,DXGI_OUTPUT_DESC* desc) {
    U i=U(p-outputs);
    *desc={};
    desc->DeviceName[0]=WCHAR(L'A'+i);
    desc->DesktopCoordinates={-LONG(i),1,800,LONG(601+i)};
    desc->AttachedToDesktop=i&1;
    desc->Monitor=reinterpret_cast<HMONITOR>(uintptr_t(1+i));
    std::printf("p%u ",i);
    return S_OK;
}
static ULONG STDMETHODCALLTYPE ReleaseOutput(IDXGIOutput* p) {
    U i=U(p-outputs);
    Check(i<12 && (acquired&(1u<<i)) && !(releases&(1u<<i)));
    releases |= 1u<<i;
    if (closing) std::printf("O%u ",i);
    return 0;
}
static HRESULT STDMETHODCALLTYPE Modes(IDXGIOutput* p,DXGI_FORMAT format,UINT flags,UINT* n,DXGI_MODE_DESC* modes) {
    Check(!flags && n);
    U h=Hash(U(p-outputs)+format);
    std::printf("%c%u.%u ",modes ? 'L' : 'N',unsigned(format),*n);
    if (!modes) {
        Check(!*n);
        if (h%17==9) return DXGI_ERROR_NOT_FOUND;
        *n=h%4;
        return h%19==13 ? E_FAIL : S_OK;
    }
    Check(*n==h%4);
    if (h%9==4) return E_FAIL;
    if (*n && h%11==1) --*n;
    for (U k=0;k<*n;++k)
        modes[k]={800+k,600+h%5,{60000+k,1001},format,DXGI_MODE_SCANLINE_ORDER_PROGRESSIVE,DXGI_MODE_SCALING_CENTERED};
    return S_OK;
}

template<class V> static void DumpAdapters(const V& adapters) {
    std::printf(" D%u ",unsigned(adapters.size()));
    for (auto& a:adapters) {
        auto& desc=a.desc;
        std::printf("%d %u %u %u %u %u %u ",int(desc.Description[0]),desc.VendorId,desc.DeviceId,
                    U(desc.DedicatedVideoMemory),U(desc.AdapterLuid.LowPart),U(a.adapter-adapter),U(a.outputs.size()));
        for (auto& o:a.outputs) {
            std::printf("%u %d %u %u ",U(o.output-outputs),int(o.desc.DeviceName[0]),o.index,U(o.modes.size()));
            floats::Print(o.desc.DesktopCoordinates);
            floats::Print(U(uintptr_t(o.desc.Monitor)));
            for (auto& m:o.modes) floats::Print(m);
        }
    }
}
template<class V> static void DumpModes(const V& list) {
    std::printf("M%u ",U(list.size()));
    for (auto& m:list) floats::Print(m);
}
template<class V,class M> static void Dump9(const V& list,const M& messages) {
    std::printf("D%u ",U(list.size()));
    for (auto& a:list) {
        std::printf("%u %u %s /%s/ %s ",a.vendorId,a.deviceId,a.driver.c_str(),a.deviceName.c_str(),a.description.c_str());
        for (auto& m:a.modes) std::printf("%u %u %u ",m.width,m.height,m.refresh);
    }
    for (auto& m:messages) std::printf("{%s}",m.c_str());
}
