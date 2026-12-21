#pragma once
#include "prim_batch.h"
#include "engine_stats.h"
#include "batchtex.h"
#include "../prim_program_fixture.h"

namespace program32 {
using namespace program_test;
using Text=stats32::Text;
using prim32::Range;

struct Binding { Range<U>* stages; U* sampler; };
struct Define { Text name,value; };
struct Technique {
    Technique *left,*parent,*right;
    Text name;
    Range<Define> defines;
    Text state,sampler;
    int program;
    Binding bindings[4];
    bool color,nil;
};
static_assert(sizeof(Technique)==0x98 && offsetof(Technique,program)==0x70);
struct Batch {
    prim32::Geometry geometry;
    float opacity;
    Text current,saved;
    bool temporary,yuv;
    U proxy;
    Technique* root;
    U size;
    Binding bindings[4];
    int program;
};
static_assert(sizeof(Batch)==0x1c0 && offsetof(Batch,root)==0x194);
static Batch batch{};
struct Sheet { U* vt; U id; };
static U ownerSlots[16],resourceSlots[18],sheetSlots[11],indexSlots[11],format,shader;
static struct { U* vt; batch32::Node listeners; } owner{ownerSlots,{}};
static U resources=P(resourceSlots);
static Sheet sheets[8]{};
static U nv,ni,released;
template<class Fn> U Address(Fn fn) { return P(reinterpret_cast<void*>(fn)); }
static U __cdecl Device() { return P(&owner); }
static U __thiscall Resources(void*) { return P(&resources); }
static U __thiscall Library(void*) { return P(&shader); }
static U* __thiscall Format(void*,U type) { Check(type==2); return &format; }
static Sheet* __thiscall Vertex(void*,U usage,U count,U* f) {
    Check(usage==1 && count==8192 && f==&format && nv<4);
    auto* v=&sheets[nv++];
    *v={sheetSlots,nv};
    return v;
}
static Sheet* __thiscall Index(void*,U usage,U count) {
    Check(usage==1 && count==12288 && ni<4);
    auto* v=&sheets[4+ni++];
    *v={indexSlots,4+ni};
    return v;
}
static void __thiscall Release(Sheet* s) { Check(s->id==++released); }

static int __stdcall Program(U library,Text* path,Text* shaderName,Range<Define>* defs,
                             Text* state,U type,U a,U b) {
    Check(library==P(&shader));
    for (auto* d=defs->start;d!=defs->end;++d)
        std::printf("{%s=%s}",d->name.c_str(),d->value.c_str());
    return Compile(path->c_str(),shaderName->c_str(),state->c_str(),type,(a&255)!=0,(b&255)!=0);
}
static Range<U> registers[4]{};
static U samplers[]{11,12,13,14};
static Binding* __thiscall Bind(void* id,U library,Binding* out,Text* name,Text* sampler) {
    Check(library==P(&shader));
    auto i=Unit(int(P(id)),name->c_str(),sampler->c_str());
    auto* ptr=stages[i].data();
    registers[i]={0,ptr,ptr+stages[i].size(),ptr+stages[i].size()};
    *out={registers+i,samplers+i};
    return out;
}

static void Prepare() {
    owner.listeners={&owner.listeners,&owner.listeners};
    HookJump(0x4332a0,reinterpret_cast<void*>(Device));
    HookJump(0x460900,reinterpret_cast<void*>(Program));
    HookJump(0x460f20,reinterpret_cast<void*>(Bind));
    ownerSlots[14]=Address(Resources);
    ownerSlots[15]=Address(Library);
    resourceSlots[5]=Address(Format);
    resourceSlots[6]=Address(Vertex);
    resourceSlots[7]=Address(Index);
    sheetSlots[1]=indexSlots[1]=Address(Release);
}
static void Create(U* atlas) {
    nv=ni=released=0;
    batch={};
    Check(Call(0x438b50,{},{P(&batch),P(atlas)})==P(&batch));
    Check(nv==4 && ni==4 && batch.geometry.vertices.limit-batch.geometry.vertices.start==8192 &&
          batch.geometry.indices.limit-batch.geometry.indices.start==12288);
}
static void Destroy() {
    Call(0x43a3d0,{},{P(&batch)});
    Check(released==8);
}
static void Select(const char* name) { Call(0x43a590,{},{P(&batch),P(name)}); }
} // namespace program32
