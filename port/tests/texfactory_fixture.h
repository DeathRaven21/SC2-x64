#pragma once
#define CINTERFACE
#include "../include/gpg/TextureFactory.h"
#include "float_fixture.h"

using namespace gpg::gal;
using U=uint32_t;

static IDirect3DDevice9 d9{};
static IDirect3DTexture9Vtbl table2{};
static IDirect3DTexture9 tex{&table2};
static IDirect3DCubeTexture9Vtbl tableCube{};
static IDirect3DCubeTexture9 cube{&tableCube};
static IDirect3DVolumeTexture9Vtbl tableVolume{};
static IDirect3DVolumeTexture9 volume{&tableVolume};
static ID3D10DeviceVtbl dt{};
static ID3D10Device d10{&dt};
static ID3D10ResourceVtbl rt{};
static ID3D10Resource resource{&rt};
static ID3D10Texture2DVtbl tt{};
static ID3D10Texture2D tex10{&tt};
static ID3D10ShaderResourceViewVtbl st{};
static ID3D10ShaderResourceView srv{&st};
static D3D10_TEXTURE2D_DESC desc;
static U kind, sourceFormat, driverFormat, levels, sequence;
static const char bytes[]="image fixture";
static void Check(bool b) { if (!b) std::abort(); }
static void Input(const void* p,size_t n) {
    Check(p && n==sizeof bytes && std::memcmp(bytes,p,n)==0);
}
static void Warning(const char* text) {
    for (;*text;++text) if (*text!='\r' && *text!='\n') std::putchar(*text);
    std::putchar('|');
}
static void Fields(U src,const char* name,U size,const U* options) {
    std::printf(" %u/%s/%u ",src,name,size);
    for (U i=0;i<8;++i) floats::Print(options[i]);
}
template<class T> static ULONG STDMETHODCALLTYPE Release(T* t) {
    char which='?';
    if ((void*)t==&tex) which='T';
    if ((void*)t==&cube) which='C';
    if ((void*)t==&volume) which='V';
    if ((void*)t==&resource) which='R';
    if ((void*)t==&tex10) which='D';
    if ((void*)t==&srv) which='S';
    Check(which!='?');
    std::putchar(which);
    return 0;
}
template<class T> static DWORD STDMETHODCALLTYPE Count(T*) { std::putchar('n'); return levels; }
template<class T,class D> static HRESULT STDMETHODCALLTYPE Level(T*,UINT i,D* out) {
    Check(!i);
    std::putchar('d');
    *out={};
    out->Format=D3DFORMAT(driverFormat);
    out->Width=desc.Width;
    out->Height=desc.Height;
    return S_OK;
}
static HRESULT WINAPI Create(IDirect3DDevice9* d,UINT w,UINT h,UINT m,DWORD usage,D3DFORMAT f,D3DPOOL pool,IDirect3DTexture9** out) {
    Check(d==&d9 && !*out);
    U args[]{w,h,m,usage,U(f),U(pool)};
    floats::Print(args);
    *out=&tex;
    return S_OK;
}
static HRESULT WINAPI Describe(const void* p,UINT n,D3DXIMAGE_INFO* info) {
    Input(p,n);
    std::putchar('g');
    *info={};
    info->ResourceType=D3DRESOURCETYPE(kind);
    info->Format=D3DFORMAT(sourceFormat);
    info->MipLevels=sequence;
    return S_OK;
}
template<class T>
static HRESULT Common(T* texture,IDirect3DDevice9* d,const void* p,UINT n,UINT w,UINT h,UINT depth,
                      UINT m,DWORD usage,D3DFORMAT f,D3DPOOL pool,DWORD filter,DWORD mip,D3DCOLOR key,
                      D3DXIMAGE_INFO* info,PALETTEENTRY* palette,T** out) {
    Input(p,n);
    Check(d==&d9 && !key && !info && !palette && !*out);
    U args[]{w,h,depth,m,usage,U(f),U(pool),filter,mip};
    floats::Print(args);
    *out=texture;
    return S_OK;
}
static HRESULT WINAPI Load(IDirect3DDevice9* d,const void* p,UINT n,UINT w,UINT h,UINT m,DWORD u,
                           D3DFORMAT f,D3DPOOL pool,DWORD filt,DWORD mip,D3DCOLOR k,D3DXIMAGE_INFO* info,
                           PALETTEENTRY* pal,IDirect3DTexture9** out) {
    return Common(&tex,d,p,n,w,h,0,m,u,f,pool,filt,mip,k,info,pal,out);
}
static HRESULT WINAPI LoadCube(IDirect3DDevice9* d,const void* p,UINT n,UINT edge,UINT m,DWORD u,
                               D3DFORMAT f,D3DPOOL pool,DWORD filt,DWORD mip,D3DCOLOR k,D3DXIMAGE_INFO* info,
                               PALETTEENTRY* pal,IDirect3DCubeTexture9** out) {
    return Common(&cube,d,p,n,edge,0,0,m,u,f,pool,filt,mip,k,info,pal,out);
}
static HRESULT WINAPI LoadVolume(IDirect3DDevice9* d,const void* p,UINT n,UINT w,UINT h,UINT depth,UINT m,DWORD u,
                                 D3DFORMAT f,D3DPOOL pool,DWORD filt,DWORD mip,D3DCOLOR k,D3DXIMAGE_INFO* info,
                                 PALETTEENTRY* pal,IDirect3DVolumeTexture9** out) {
    return Common(&volume,d,p,n,w,h,depth,m,u,f,pool,filt,mip,k,info,pal,out);
}
static HRESULT WINAPI Load10(ID3D10Device* d,const void* p,size_t n,void* info,void* pump,ID3D10Resource** out) {
    Check(d==&d10 && !info && !pump && !*out);
    Input(p,n);
    std::putchar('l');
    *out=&resource;
    return S_OK;
}
static HRESULT STDMETHODCALLTYPE FindTexture(ID3D10Resource* t,REFIID iid,void** out) {
    Check(t==&resource && iid.Data1==0x9b7e4c04 && !*out);
    std::putchar('q');
    *out=&tex10;
    return S_OK;
}
static HRESULT STDMETHODCALLTYPE Create10(ID3D10Device* d,const D3D10_TEXTURE2D_DESC* p,
                                           const D3D10_SUBRESOURCE_DATA* data,ID3D10Texture2D** out) {
    Check(d==&d10 && !data && !*out);
    floats::Print(*p);
    *out=&tex10;
    return S_OK;
}
static void STDMETHODCALLTYPE Describe10(ID3D10Texture2D* t,D3D10_TEXTURE2D_DESC* out) {
    Check(t==&tex10);
    std::putchar('b');
    *out=desc;
}
static HRESULT STDMETHODCALLTYPE View(ID3D10Device* d,ID3D10Resource* r,const D3D10_SHADER_RESOURCE_VIEW_DESC* p,
                                      ID3D10ShaderResourceView** out) {
    Check(d==&d10 && (void*)r==&tex10 && !*out);
    floats::Print(*p);
    *out=&srv;
    return S_OK;
}
static void Setup() {
    table2.Release=Release;
    table2.GetLevelCount=Count;
    table2.GetLevelDesc=Level;
    tableVolume.Release=Release;
    tableVolume.GetLevelCount=Count;
    tableVolume.GetLevelDesc=Level;
    tableCube.Release=Release;
    tableCube.GetLevelCount=Count;
    tableCube.GetLevelDesc=Level;
    dt.CreateTexture2D=Create10;
    dt.CreateShaderResourceView=View;
    rt.QueryInterface=FindTexture;
    rt.Release=Release;
    tt.GetDesc=Describe10;
    tt.Release=Release;
    st.Release=Release;
}
