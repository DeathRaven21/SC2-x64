#pragma once
#define CINTERFACE
#include <windows.h>
#include <d3d9.h>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>

namespace presets {
using U=uint32_t;

static IDirect3DDevice9Vtbl methods{};
static IDirect3DDevice9 device{&methods};
static U calls,filters,anisotropy;
static const char* path;
static std::string chunk;

static HRESULT WINAPI Caps(IDirect3DDevice9* object,D3DCAPS9* caps) {
    if (object!=&device) std::abort();
    ++calls;
    *caps={};
    static_assert(offsetof(D3DCAPS9,TextureCaps)==0x3c && offsetof(D3DCAPS9,TextureFilterCaps)==0x40);
    static_assert(offsetof(D3DCAPS9,MaxAnisotropy)==0x6c);
    caps->TextureCaps=filters;
    caps->TextureFilterCaps=~filters;
    caps->MaxAnisotropy=anisotropy;
    return S_OK;
}

static void State(U id,U value,U extra) { std::printf(" %u:%x:%x",id,value,extra); }

void Test(const char* force);
void TestInsert(U seed);

static std::string Script(U i) {
    if (i%32==31) return "Presets={SamplerStates={},RenderStates={}}";
    static const char* filter[]{"'anisotropic'","'AnIsOtRoPiC'","'point'","'linear'","'none'","'?'","nil"};
    static const char* number[]{"-99","-1","0","1","2","3.9","'10'","'21'","16","99","nil","false","'oops'"};
    static const char* word[]{"'wrap'","'CLAMP'","'MirrorOnce'","'mirror'","'Border'","'unknown'","nil"};
    static const char* boolean[]{"true","false","0","'false'","nil"};
    static const char* blend[]{"'srcalpha'","'INVDESTALPHA'","'zero'","'blendfactor'","'bad'","nil"};
    static const char* cmp[]{"'never'","'GreaterEqual'","'Always'","'Notequal'","'bad'","nil"};
    static const char* op[]{"'keep'","'decr'","'replace'","'incrsat'","'invert'","'?'","nil"};
    static const char* blendOp[]{"'subtract'","'REVSUBTRACT'","'min'","'max'","'?'","nil"};
    static const char* cull[]{"'none'","'cw'","'ccw'","'?'","nil"};
    U seed=i*2654435761u;
    auto pick=[&](const auto& options) {
        seed=seed*1664525u+1013904223u;
        return options[(seed>>8)%(sizeof(options)/sizeof(*options))];
    };
    const char* minFilter=(i&8) ? pick(filter) : "'anisotropic'";
    const char* magFilter=(i&16) ? pick(filter) : "'anisotropic'";
    std::string code="Presets={ SamplerStates={ Main={";
    auto put=[&](const char* name,const char* value) {
        code+=name;
        code+='=';
        code+=value;
        code+=',';
    };
    put("MipBias",pick(number));
    put("MaxMipLevel",pick(number));
    put("BorderColor",pick(number));
    put("MaxAniso",pick(number));
    put("MinFilter",minFilter);
    put("MagFilter",magFilter);
    put("MipFilter",pick(filter));
    put("WWrap",pick(word));
    put("VWrap",pick(word));
    put("UWrap",pick(word));
    code+=" ignored=1 }, Second={minfilter='point'}, LongSamplerNameForMipLevels={UWrap='clamp'},"
          " [7]={MipBias=-20}, Fine={MaxMipLevel=3+5}, Empty={} }, RenderStates={ Opaque={";
    put("ZFunc",pick(cmp));
    put("ZWrite",pick(boolean));
    put("ZEnable",pick(boolean));
    put("StencilRef",pick(number));
    put("StencilMask",pick(number));
    put("StencilWriteMask",pick(number));
    put("StencilPass",pick(op));
    put("StencilZFail",pick(op));
    put("StencilFail",pick(op));
    put("StencilFunc",pick(cmp));
    put("StencilEnable",pick(boolean));
    put("ColorWrite",pick(number));
    put("CullMode",pick(cull));
    put("AlphaBlendEnable",pick(boolean));
    put("SeparateAlphaBlendEnable",pick(boolean));
    put("AlphaTestEnable",pick(boolean));
    put("AlphaRef",pick(number));
    put("AlphaFunc",pick(cmp));
    put("SrcBlend",pick(blend));
    put("DestBlend",pick(blend));
    put("BlendOp",pick(blendOp));
    put("SrcBlendAlpha",pick(blend));
    put("DestBlendAlpha",pick(blend));
    put("BlendOpAlpha",pick(blendOp));
    code+=" }, LongRenderStateNameForBlend={AlphaBlendEnable=true,ColorWrite=15},"
          " Blended={DestBlend='srcalpha'}, Empty={}, [4]={ZWrite=true} } }";
    if ((i&31)==6) {
        // Exercise balancing in both directions regardless of Lua iteration order.
        for (U j=0;j<30;++j)
            code+=" Presets.SamplerStates.S"+std::to_string((j*37+i)%41)+"={}";
    }
    return code;
}

static int Run(int argc,char** argv) {
    methods.GetDeviceCaps=Caps;
    U count=argc>1 ? std::atoi(argv[1]) : 512;
    for (U i=0;i<count;++i) {
        calls=0;
        filters=((i&1) ? 0x400u : 0u) | ((i&2) ? 0x4000000u : 0u);
        static const U max[]{0,1,2,4,8,16,64};
        anisotropy=max[(i/4)%7];
        chunk=Script(i);
        path=(i&1) ? "state_presets.lua" : "state.lua";
        static const char* force[]{"MAIN","mAiN","absent","second","7"};
        Test(force[i%5]);
        TestInsert(i);
        std::printf(" calls=%u\n",calls);
    }
    return 0;
}
} // namespace presets
