#pragma once
#define CINTERFACE
#include "../include/gpg/TextureFactory.h"
#include "../include/gpg/Dxt5.h"
#include "float_fixture.h"
#include <fcntl.h>
#include <io.h>
#include <vector>
using namespace gpg::gal;
using U=uint32_t;

static ID3D10DeviceVtbl dt{};
static ID3D10Device dev{&dt};
static ID3D10ResourceVtbl rt{};
static ID3D10Resource image{&rt};
static ID3D10Texture2DVtbl tt{};
static ID3D10Texture2D t{&tt},copy{&tt};
static D3D10_TEXTURE2D_DESC desc;
static std::vector<char> raw, padded;
static U stride;
static bool fail;
static void Check(bool b) { if (!b) std::abort(); }
static void Store(char* p,U word) { std::memcpy(p,&word,4); }
static HRESULT WINAPI Decode(ID3D10Device* d,const void* src,size_t n,void* options,void* pump,ID3D10Resource** out) {
    Check(d==&dev && src==raw.data() && n==raw.size() && options && !pump && !*out);
    auto* opts=static_cast<U*>(options);
    for (int i=0;i<12;++i) floats::Print(opts[i]);
    void* info;
    std::memcpy(&info,opts+12,sizeof info);
    Check(!info);
    if (fail) return E_FAIL;
    *out=&image;
    return S_OK;
}
static HRESULT STDMETHODCALLTYPE Find(ID3D10Resource* p,REFIID id,void** out) {
    Check(p==&image && id.Data1==0x9b7e4c04 && !*out);
    std::putchar('Q');
    *out=&t;
    return S_OK;
}
static ULONG STDMETHODCALLTYPE DropImage(ID3D10Resource* p) {
    Check(p==&image);
    std::putchar('R');
    return 0;
}
static ULONG STDMETHODCALLTYPE DropTexture(ID3D10Texture2D* p) {
    Check(p==&t || p==&copy);
    std::putchar(p==&t ? 't' : 's');
    return 0;
}
static void STDMETHODCALLTYPE Describe(ID3D10Texture2D* p,D3D10_TEXTURE2D_DESC* out) {
    Check(p==&t);
    std::putchar('D');
    *out=desc;
}
static HRESULT STDMETHODCALLTYPE Create(ID3D10Device* d,const D3D10_TEXTURE2D_DESC* info,
                                        const D3D10_SUBRESOURCE_DATA* data,ID3D10Texture2D** out) {
    Check(d==&dev && !data && !*out);
    floats::Print(*info);
    *out=&copy;
    return S_OK;
}
static void STDMETHODCALLTYPE Copy(ID3D10Device* d,ID3D10Resource* dst,ID3D10Resource* src) {
    Check(d==&dev && (void*)dst==&copy && (void*)src==&t);
    std::putchar('C');
}
static HRESULT STDMETHODCALLTYPE Map(ID3D10Texture2D* p,UINT n,D3D10_MAP mode,UINT flags,D3D10_MAPPED_TEXTURE2D* out) {
    Check(p==&copy && !n && mode==D3D10_MAP_READ && !flags);
    out->pData=padded.data();
    out->RowPitch=stride;
    std::putchar('M');
    return S_OK;
}
static void STDMETHODCALLTYPE Unmap(ID3D10Texture2D* p,UINT n) {
    Check(p==&copy && !n);
    std::putchar('U');
}
static void Setup() {
    dt.CreateTexture2D=Create;
    dt.CopyResource=Copy;
    rt.QueryInterface=Find;
    rt.Release=DropImage;
    tt.Release=DropTexture;
    tt.GetDesc=Describe;
    tt.Map=Map;
    tt.Unmap=Unmap;
}
