#pragma once
#include "disk_fixture.h"
#include <direct.h>
#include <windows.h>
#include <d3dx9.h>

namespace shaderbuild {
using namespace disk_fixture;
using Defines=std::vector<std::pair<std::string,std::string>>;
static constexpr char global[]="/effects/global_constants.hlsl",path[]="/effects/primary.hlsl";
static constexpr U semantics=47;
static U n,created,released,attempts,vsSlots,psSlots;
static bool archives;
static void Number(U v) { std::printf(" %x",v); }
static void Name(const char* name) { std::printf("[%s]",name); }
template<class T> static void* Fn(T p) { return reinterpret_cast<void*>(p); }

struct Stub { void** vf; U number; };
static void* slots[120],*shader[3];
static Stub device{slots,0};
static HRESULT __stdcall Caps(Stub* self,D3DCAPS9* out) {
    Expect(self==&device);
    *out={};
    out->VertexShaderVersion=D3DVS_VERSION(3,0);
    out->PixelShaderVersion=D3DPS_VERSION(3,0);
    out->MaxAnisotropy=8;
    out->TextureCaps=D3DPTEXTURECAPS_MIPMAP;
    std::putchar('C');
    return S_OK;
}
static ULONG __stdcall Release(Stub* s) {
    std::putchar('D');
    Number(s->number);
    ++released;
    delete s;
    return 0;
}
template<bool pixel> static HRESULT __stdcall Create(Stub* self,const DWORD* code,Stub** out) {
    Expect(self==&device && code && code[0]==(pixel ? 0xffff0300u : 0xfffe0300u));
    std::putchar(pixel ? 'P' : 'V');
    Number(code[1]);
    ++attempts;
    if (!archives && (n&(pixel ? 32 : 16))) {
        *out=nullptr;
        return E_FAIL;
    }
    *out=new Stub{shader,++created};
    return S_OK;
}
static void Code(ID3DXBuffer* bytes,bool valid) {
    std::putchar(valid ? '+' : '-');
    if (!bytes) { Number(0); return; }
    U count=bytes->GetBufferSize();
    Number(count);
    std::putchar('|');
    std::fwrite(bytes->GetBufferPointer(),1,count,stdout);
}
static void Sampler(const char* name,const U* begin,const U* end,bool pixel) {
    Name(name);
    for (auto p=begin;p!=end;++p) {
        Number(*p);
        ++(pixel ? psSlots : vsSlots);
    }
}
static void Constant(int index,const D3DXCONSTANT_DESC& d,ID3DXConstantTable* table,
                     D3DXHANDLE handle) {
    Expect(table && handle && d.Name);
    Number(index);
    Name(d.Name);
    Number(d.RegisterSet);
    Number(d.RegisterIndex);
    Number(d.RegisterCount);
    Number(d.Class);
    Number(d.Type);
    Number(d.Rows);
    Number(d.Columns);
    Number(d.Elements);
    Number(d.StructMembers);
    Number(d.Bytes);
    D3DXCONSTANT_DESC again{};
    UINT count=1;
    Expect(table->GetConstantDesc(handle,&again,&count)==S_OK && count==1);
    Expect(!std::strcmp(again.Name,d.Name) && again.RegisterIndex==d.RegisterIndex);
}
static void Pair(int vertex,int pixel) { Number(vertex); Number(pixel); }
template<class T> static void Preset(const char* name,const T* begin,const T* end,bool sampler) {
    Name(name);
    for (auto p=begin;p!=end;++p) {
        Number(p->state);
        Number(p->value);
        if (sampler) Number(p->extra);
    }
}
template<class F> static void Requests(F get) {
    Defines defs{{"EXTRA",std::to_string(n+1)}};
    if (n&1) defs.emplace_back("DEPTH","1");
    if (n&2) defs.emplace_back("ADDITIONAL","1");
    if (n&4) defs.emplace_back("NO_VERTEX","1");
    if (n&8) defs.emplace_back("NO_PIXEL","1");
    auto request=[&](const char* name) {
        int index=get(defs,name);
        Number(index);
        return index;
    };
    int first=request("Normal");
    Expect(first==((n&12) ? -1 : 0));
    if (first>=0) {
        Expect(request("normal")==first);
        Expect(request("alpha")==1);
    }
    defs.clear();
    defs.emplace_back("EXTRA","2");
    defs.emplace_back("CHANGED","1");
    int second=request("Normal");
    if (first>=0) Expect(second==-1);
    defs.pop_back();
    defs.emplace_back("RECOVER","1");
    request("Alpha");
}
static void Exercise(const char*);
} // namespace shaderbuild
