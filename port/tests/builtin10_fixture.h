#pragma once
#define CINTERFACE
#include "../include/gpg/RuntimeD3D10.h"
#include "float_fixture.h"
#include <d3dcompiler.h>

namespace builtin10 {
using namespace gpg::gal;
using U=uint32_t;
using Dev=ID3D10Device;
static ID3D10DeviceVtbl deviceTable{};
static Dev d{&deviceTable};
static Dev* active=&d;
static ID3D10EffectVtbl effectsTable{};
static ID3D10Effect effects[]{{&effectsTable},{&effectsTable}};
static ID3D10EffectTechniqueVtbl techTable{};
static ID3D10EffectTechnique tech{&techTable};
static ID3D10EffectPassVtbl passTable{};
static ID3D10EffectPass pass{&passTable};
static ID3D10BufferVtbl bufferTable{};
static ID3D10Buffer buffer{&bufferTable};
static ID3D10InputLayoutVtbl layoutTable{};
static ID3D10InputLayout layout{&layoutTable};
static U shaderIndex,flags,sequence;
static bool validateSource;
static BYTE signature[37]{};
static void Require(bool b) { if (!b) std::abort(); }
static void PrintSource(const void* p,size_t n) {
    static const char digits[]="0123456789abcdef";
    auto* bytes=static_cast<const unsigned char*>(p);
    for (size_t i=0; i<n; ++i) {
        std::putchar(digits[bytes[i]>>4]);
        std::putchar(digits[bytes[i]&15]);
    }
    std::putchar(' ');
}
static void CheckCompiler(const void* src,size_t bytes,UINT opts) {
    // This is a separate offline compilation. No device or window is created.
    auto h=LoadLibraryExW(L"d3dcompiler_42.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
    auto compile=reinterpret_cast<decltype(&D3DCompile)>(GetProcAddress(h,"D3DCompile"));
    Require(compile);
    ID3DBlob *code=nullptr,*errors=nullptr;
    HRESULT hr=compile(src,bytes,nullptr,nullptr,nullptr,nullptr,"fx_4_0",opts,0,&code,&errors);
    if (errors) {
        if (FAILED(hr)) std::fprintf(stderr,"%s\n",static_cast<const char*>(errors->lpVtbl->GetBufferPointer(errors)));
        errors->lpVtbl->Release(errors);
    }
    Require(SUCCEEDED(hr) && code);
    PrintSource(src,bytes);
    PrintSource(code->lpVtbl->GetBufferPointer(code),code->lpVtbl->GetBufferSize(code));
    code->lpVtbl->Release(code);
    FreeLibrary(h);
}
static HRESULT WINAPI Compile(const void* src,size_t bytes,const char* name,const D3D10_SHADER_MACRO* macros,
        ID3D10Include* inc,UINT opts,UINT fx,Dev* dev,ID3D10EffectPool* pool,ID3DX10ThreadPump* thread,
        ID3D10Effect** out,ID3D10Blob** errors) {
    Require(dev==active && !name && !macros && !inc && opts==0x800 && !fx && !pool && !thread && !errors);
    Require(shaderIndex<2 && bytes==(shaderIndex ? 0x411 : 0x1e6d) && !*out);
    std::printf("fx%u ",U(bytes));
    if (validateSource) CheckCompiler(src,bytes,opts);
    *out=effects+shaderIndex++;
    return S_OK;
}
static ID3D10EffectTechnique* STDMETHODCALLTYPE Technique(ID3D10Effect* e,const char* name) {
    Require(e==effects+1);
    std::printf("T%s ",name);
    return &tech;
}
static ID3D10EffectPass* STDMETHODCALLTYPE Pass(ID3D10EffectTechnique* t,UINT index) {
    Require(t==&tech && index==0);
    std::putchar('P');
    return &pass;
}
static HRESULT STDMETHODCALLTYPE Signature(ID3D10EffectPass* p,D3D10_PASS_DESC* desc) {
    Require(p==&pass);
    desc->pIAInputSignature=signature;
    desc->IAInputSignatureSize=sizeof signature;
    std::putchar('D');
    return S_OK;
}
static HRESULT STDMETHODCALLTYPE Buffer(Dev* dev,const D3D10_BUFFER_DESC* desc,
                                       const D3D10_SUBRESOURCE_DATA* data,ID3D10Buffer** out) {
    Require(dev==active && desc->ByteWidth==80 && !*out);
    floats::Print(*desc);
    floats::Print(data->SysMemPitch);
    floats::Print(data->SysMemSlicePitch);
    PrintSource(data->pSysMem,desc->ByteWidth);
    if (flags&1) return E_FAIL;
    *out=&buffer;
    return S_OK;
}
static HRESULT STDMETHODCALLTYPE Layout(Dev* dev,const D3D10_INPUT_ELEMENT_DESC* desc,UINT n,
                                       const void* input,SIZE_T size,ID3D10InputLayout** out) {
    Require(dev==active && input==signature && n==2 && size==sizeof signature && !*out);
    for (U i=0;i<n;++i) {
        auto& e=desc[i];
        std::printf("%s %u %u %u %u %u %u ",e.SemanticName,e.SemanticIndex,U(e.Format),e.InputSlot,
                    e.AlignedByteOffset,U(e.InputSlotClass),e.InstanceDataStepRate);
    }
    if (flags&2) return E_FAIL;
    *out=&layout;
    return S_OK;
}
static ULONG STDMETHODCALLTYPE DropEffect(ID3D10Effect* p) { std::putchar(p==effects?'L':'F'); return 0; }
static ULONG STDMETHODCALLTYPE DropBuffer(ID3D10Buffer* p) { Require(p==&buffer); std::putchar('V'); return 0; }
static ULONG STDMETHODCALLTYPE DropLayout(ID3D10InputLayout* p) { Require(p==&layout); std::putchar('I'); return 0; }
static HMODULE WINAPI Load(const char* s) {
    std::printf("+%s ",s);
    return reinterpret_cast<HMODULE>(uintptr_t(++sequence));
}
static FARPROC WINAPI Lookup(HMODULE module,const char* name) {
    std::printf("%u.%s ",U(uintptr_t(module)),name);
    return reinterpret_cast<FARPROC>(reinterpret_cast<void*>(Compile));
}
static BOOL WINAPI Unload(HMODULE module) {
    std::printf("-%u ",U(uintptr_t(module)));
    return TRUE;
}
static void Setup() {
    effectsTable.GetTechniqueByName=Technique;
    techTable.GetPassByIndex=Pass;
    passTable.GetDesc=Signature;
    deviceTable.CreateBuffer=Buffer;
    deviceTable.CreateInputLayout=Layout;
    effectsTable.Release=DropEffect;
    bufferTable.Release=DropBuffer;
    layoutTable.Release=DropLayout;
}
template<class F>
static int Run(int n,F run) {
    Setup();
    for (int i=0;i<n;++i) {
        validateSource=i==0;
        flags=i&3; shaderIndex=sequence=0;
        run();
        Require(shaderIndex==2 && sequence==3);
        std::puts("");
    }
    return 0;
}
} // namespace builtin10
