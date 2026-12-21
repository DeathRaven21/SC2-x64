#pragma once
#define CINTERFACE
#include "../include/gpg/EffectFactory.h"
#include "effectctx_fixture.h"

namespace factory {
using U=uint32_t;
using namespace gpg::gal;
static IDirect3DDevice9 device9{};
static ID3DXEffectStateManager manager{};
static ID3DXEffectCompilerVtbl compilerTable{};
static ID3DXEffectCompiler compiler{&compilerTable};
static ID3DXEffectVtbl table9{};
static ID3DXEffect effect9{&table9};
static ID3DXBufferVtbl dataTable{};
static ID3DXBuffer code{&dataTable}, errors9{&dataTable};
static ID3DXEffectPoolVtbl poolTable{};
static ID3DXEffectPool pool{&poolTable};

static ID3D10Device device10{};
static ID3D10EffectVtbl table10{};
static ID3D10Effect effect10{&table10};
static ID3D10BlobVtbl blobTable{};
static ID3D10Blob errors10{&blobTable};

static U trial, stage, source, length, codeSize, option;
static char input[64], binary[64], message[64];
static bool usePool, opened, shortWrite;
static const D3DXMACRO* firstMacros;
static U Owners();
static void Check(bool ok) { if (!ok) std::abort(); }
static void Mark(char c) { std::putchar(c); }
static HRESULT Status(U step) { return stage==step ? E_FAIL : ((trial&1) ? S_OK : S_FALSE); }
static void Data(const void* ptr,size_t n,const char* expected,U size) {
    Check(n==size && (!n || !std::memcmp(ptr,expected,n)));
    std::printf("[%u]",U(n));
}
template<class T> static void Macros(const T* list) {
    if (!list) { Mark('-'); return; }
    for (unsigned i=0; i<48; ++i) {
        if (!list[i].Name) {
            Check(!list[i].Definition);
            Mark('.');
            return;
        }
        effectctx::Pair(list[i].Name,list[i].Definition);
    }
    std::abort();
}

static HRESULT WINAPI Parse(const char* ptr, UINT n, const D3DXMACRO* defs, ID3DXInclude* inc, DWORD flags,
                            ID3DXEffectCompiler** out, ID3DXBuffer** errors) {
    Check(!*out && !*errors && !inc);
    Mark('P');
    floats::Print(flags);
    floats::Print(Owners());
    Data(ptr,n,input,length);
    firstMacros=defs;
    Macros(defs);
    if (stage!=1 || (option&1)) *out=&compiler;
    if (option&2) *errors=&errors9;
    return Status(1);
}
static HRESULT WINAPI Compile(ID3DXEffectCompiler* self,DWORD flags,ID3DXBuffer** out,ID3DXBuffer** errors) {
    Check(self==&compiler && !*out && !*errors);
    Mark('C');
    floats::Print(flags);
    if (stage!=2 || (option&1)) *out=&code;
    if (option&4) *errors=&errors9;
    return Status(2);
}
static HRESULT WINAPI Create9(IDirect3DDevice9* d,const void* ptr,UINT n,const D3DXMACRO* defs,ID3DXInclude* inc,
                              DWORD flags,ID3DXEffectPool* p,ID3DXEffect** out,ID3DXBuffer** errors) {
    Check(d==&device9 && !*out && !*errors && !inc && defs==firstMacros && p==(usePool?&pool:nullptr));
    Mark('9');
    floats::Print(flags);
    Data(ptr,n,binary,codeSize);
    Macros(defs);
    if (stage!=3 || (option&1)) *out=&effect9;
    if (option&8) *errors=&errors9;
    return Status(3);
}
static HRESULT WINAPI State9(ID3DXEffect* e,ID3DXEffectStateManager* m) {
    Check(e==&effect9 && m==&manager);
    Mark('S');
    return Status(4);
}
static HRESULT WINAPI Create10(const void* ptr,size_t n,const char* filename,const D3D10_SHADER_MACRO* defs,
                               ID3D10Include* inc,UINT flags,UINT fxflags,ID3D10Device* d,ID3D10EffectPool* p,
                               ID3DX10ThreadPump* pump,ID3D10Effect** out,ID3D10Blob** errors) {
    Check(!filename && !inc && d==&device10 && !p && !pump && !*out && !*errors);
    Mark('T');
    floats::Print(flags);
    floats::Print(fxflags);
    floats::Print(Owners());
    Data(ptr,n,input,length);
    Macros(defs);
    if (trial%3 || (option&1)) *out=&effect10;
    if (option&4) *errors=&errors10;
    return trial%3 ? S_OK : E_FAIL;
}
template<class T> static ULONG WINAPI Release(T* p) {
    if ((void*)p==&compiler) Mark('c');
    else if ((void*)p==&code) Mark('d');
    else if ((void*)p==&errors9) Mark('e');
    else if ((void*)p==&errors10) Mark('E');
    else if ((void*)p==&effect9) Mark('r');
    else if ((void*)p==&effect10) Mark('R');
    else if ((void*)p==&pool) Mark('p');
    else std::abort();
    return 0;
}
static void* WINAPI Ptr(ID3DXBuffer* b) {
    Mark(b==&code?'B':'m');
    return b==&code ? binary : message;
}
static DWORD WINAPI Size(ID3DXBuffer* b) { Check(b==&code); Mark('b'); return codeSize; }
static void* WINAPI Error(ID3D10Blob* b) { Check(b==&errors10); Mark('M'); return message; }
static void Opened(const char* name) { std::printf("O(%s)",name); }
static U Write(const char* p,U n) {
    Mark('W');
    Data(p,n,binary,codeSize);
    return (shortWrite && n) ? n-1 : n;
}
static void Setup() {
    compilerTable.CompileEffect=Compile;
    compilerTable.Release=Release;
    dataTable.GetBufferPointer=Ptr;
    dataTable.GetBufferSize=Size;
    dataTable.Release=Release;
    table9.SetStateManager=State9;
    table9.Release=Release;
    poolTable.Release=Release;
    table10.Release=Release;
    blobTable.GetBufferPointer=Error;
    blobTable.Release=Release;
}

} // namespace factory
