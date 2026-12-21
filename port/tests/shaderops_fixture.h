#pragma once
#include "float_fixture.h"
#include <algorithm>
#include <array>
#include <string>
#include <utility>
#include <vector>
#include <windows.h>
#include <d3d9.h>

namespace shaderops {
using U=uint32_t;
using Defines=std::vector<std::pair<std::string,std::string>>;
using Names=std::vector<std::string>;
static void Verify(bool ok,int line) {
    if (!ok) {
        std::fprintf(stderr,"shaderops check at line %i\n",line);
        std::abort();
    }
}
#define Expect(ok) Verify(bool(ok),__LINE__)
template<class... Args> static void Emit(char c,Args... values) {
    std::putchar(c);
    (floats::Print(U(values)),...);
}
template<class F> static void* Fn(F f) { return reinterpret_cast<void*>(f); }

struct RenderStub { void** vf; U number; };
struct State { U state,value,extra; };
static void* stateSlots[21],*deviceSlots[120],*comSlots[3];
static RenderStub manager{stateSlots,0},device{deviceSlots,1},objects[96];
static U maxAniso,created,released;
static HRESULT result;
static bool missingStage;
static State render[4],sampler[6],extra[2];

static ULONG __stdcall Release(RenderStub* s) {
    Emit('D',s->number);
    ++released;
    return 0;
}
static HRESULT __stdcall Vertex(RenderStub* self,RenderStub* shader) {
    Expect(self==&manager);
    Emit('V',shader ? shader->number : 0);
    return result;
}
static HRESULT __stdcall Pixel(RenderStub* self,RenderStub* shader) {
    Expect(self==&manager);
    Emit('P',shader ? shader->number : 0);
    return result;
}
static HRESULT __stdcall RenderState(RenderStub* self,U name,U value) {
    Expect(self==&manager);
    Emit('R',name,value);
    return result;
}
static HRESULT __stdcall SamplerState(RenderStub* self,U slot,U name,U value) {
    Expect(self==&manager);
    Emit('S',slot,name,value);
    return result;
}
static HRESULT __stdcall Caps(RenderStub* self,D3DCAPS9* caps) {
    Expect(self==&device);
    *caps={};
    caps->MaxAnisotropy=maxAniso;
    return S_OK;
}
static void Prepare() {
    stateSlots[7]=Fn(RenderState);
    stateSlots[10]=Fn(SamplerState);
    stateSlots[13]=Fn(Vertex);
    stateSlots[17]=Fn(Pixel);
    deviceSlots[7]=Fn(Caps);
    comSlots[2]=Fn(Release);
}
static RenderStub* NewObject() {
    Expect(created<std::size(objects));
    auto& s=objects[created++];
    s={comSlots,created};
    return &s;
}
static bool CompileTrace(const char* path,const char* name,U flags,bool opt,const Defines& defs) {
    std::printf("C[%s/%s]",path,name);
    Emit('f',flags,opt,defs.size());
    for (auto& [k,v]:defs) std::printf("(%s=%s)",k.c_str(),v.c_str());
    return std::strcmp(path,"error.hlsl")!=0;
}
static void Describe(const U* first,const U* last,bool hasSampler,bool same) {
    Emit('B',hasSampler,same);
    for (;first!=last;++first) floats::Print(*first);
    std::putchar('|');
}
} // namespace shaderops
