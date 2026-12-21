#pragma once
#include "../include/gpg/RuntimeD3D10.h"
#include "../include/gpg/VertexFormat.h"
#include "float_fixture.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

namespace warp10 {
using namespace gpg::gal;
using U=uint32_t;
static void Require(bool ok,const char* operation) {
    if (!ok) { std::fprintf(stderr,"Failed: %s\n",operation); std::exit(3); }
}
static void Verify(HRESULT hr,const char* op) {
    if (FAILED(hr)) { std::fprintf(stderr,"%s failed %08lx\n",op,(unsigned long)hr); std::exit(4); }
}
template<class T> struct Owned {
    T* p=nullptr;
    Owned()=default;
    Owned(const Owned&)=delete;
    ~Owned() { if (p) p->Release(); }
};
struct SystemLibrary {
    HMODULE module;
    explicit SystemLibrary(const char* dll):module(LoadLibraryExA(dll,nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32)) {
        Require(module,dll);
    }
    SystemLibrary(const SystemLibrary&)=delete;
    ~SystemLibrary() { FreeLibrary(module); }
    template<class T> T Get(const char* name) const {
        auto* fn=GetProcAddress(module,name);
        Require(fn,name);
        return reinterpret_cast<T>(fn);
    }
};

static void Layout(U index,bool ok,const U* strides,size_t n) {
    std::printf("layout %u %u",index,unsigned(ok));
    for (size_t i=0;i<n;++i) std::printf(" %u",strides[i]);
    std::putchar('\n');
}
template<class Draw>
static void Render(ID3D10Device* d,U n,Draw draw) {
    floats::Random rng{0xbb3820};
    for (U i=0;i<n;++i) {
        // Odd source sizes avoid half-texel ties when downsampling.
        U sw=1+2*(rng.Next()%29),sh=1+2*(rng.Next()%23);
        U w=1+(rng.Next()%64),h=1+(rng.Next()%48);
        if (i%5==0) { w=sw; h=sh; }
        if (i%5==1) { w=sw*2; h=sh*2; }
        if (i%5==2) { w=1; h=1; }
        std::vector<U> pixels(sw*sh);
        for (auto& x:pixels) x=rng.Next();
        D3D10_TEXTURE2D_DESC desc{};
        desc.Width=sw; desc.Height=sh;
        desc.MipLevels=desc.ArraySize=desc.SampleDesc.Count=1;
        desc.Format=DXGI_FORMAT_R8G8B8A8_UNORM;
        desc.Usage=D3D10_USAGE_IMMUTABLE;
        desc.BindFlags=D3D10_BIND_SHADER_RESOURCE;
        D3D10_SUBRESOURCE_DATA data{pixels.data(),sw*4,0};
        Owned<ID3D10Texture2D> source,dest,staging;
        Owned<ID3D10ShaderResourceView> shader;
        Owned<ID3D10RenderTargetView> target;
        Verify(d->CreateTexture2D(&desc,&data,&source.p),"source");
        Verify(d->CreateShaderResourceView(source.p,nullptr,&shader.p),"shader view");
        desc.Width=w; desc.Height=h;
        desc.Usage=D3D10_USAGE_DEFAULT;
        desc.BindFlags=D3D10_BIND_RENDER_TARGET;
        Verify(d->CreateTexture2D(&desc,nullptr,&dest.p),"target");
        Verify(d->CreateRenderTargetView(dest.p,nullptr,&target.p),"target view");
        desc.Usage=D3D10_USAGE_STAGING;
        desc.BindFlags=0; desc.CPUAccessFlags=D3D10_CPU_ACCESS_READ;
        Verify(d->CreateTexture2D(&desc,nullptr,&staging.p),"staging");
        D3D10_VIEWPORT old{3,4,73,47,0.125f,0.875f},restored{};
        d->RSSetViewports(1,&old);
        const float clear[4]{0,1,0,1};
        d->ClearRenderTargetView(target.p,clear);
        draw(target.p,w,h,shader.p);
        UINT count=1;
        d->RSGetViewports(&count,&restored);
        Require(count==1 && !std::memcmp(&old,&restored,sizeof old),"restore viewport");
        Owned<ID3D10RenderTargetView> previous;
        d->OMGetRenderTargets(1,&previous.p,nullptr);
        Require(!previous.p,"restore render target");
        d->CopyResource(staging.p,dest.p);
        D3D10_MAPPED_TEXTURE2D map{};
        Verify(staging.p->Map(0,D3D10_MAP_READ,0,&map),"map");
        std::printf("%ux%u>%ux%u ",sw,sh,w,h);
        for (U y=0; y<h; ++y) {
            auto* row=reinterpret_cast<const U*>(static_cast<const unsigned char*>(map.pData)+y*map.RowPitch);
            for (U x=0; x<w; ++x) {
                U sx=(2*x+1)*sw/(2*w), sy=(2*y+1)*sh/(2*h);
                U expected=pixels[sx+sw*sy];
                if (row[x]!=expected) {
                    std::fprintf(stderr,"case %u (%u,%u) expected %08x got %08x\n",i,x,y,expected,row[x]);
                    std::exit(5);
                }
                floats::Print(row[x]);
            }
        }
        staging.p->Unmap(0);
        std::putchar('\n');
    }
    d->ClearState();
    d->Flush();
}
template<class Test>
static int Run(int argc,char** argv,Test test) {
    SystemLibrary lib("d3d10.dll");
    Owned<ID3D10Device> d;
    auto create=lib.Get<decltype(&D3D10CreateDevice)>("D3D10CreateDevice");
    // Software device only, no window, swap chain or hardware fallback.
    Verify(create(nullptr,D3D10_DRIVER_TYPE_WARP,nullptr,0,D3D10_SDK_VERSION,&d.p),"D3D10 WARP");
    test(d.p,argc>1 ? U(std::atoi(argv[1])) : 128);
    return 0;
}
} // namespace warp10
