#pragma once
#include "terrain_asset.h"
#include "engine_stats.h"
#include "../terrainupload_fixture.h"
#include <deque>

namespace terraingpu {
using stats32::Text;
using stats32::Vector;
struct DefinePair { Text name,value; };
struct Sample { Vector<U>* stages; U* sampler; };
struct Pass { int program; Sample slots[22]; };
struct Sheet { U* methods; U id; };
struct Shared { Sheet* sheet; U* counts; };
struct Material {
    U data;
    Text file,technique;
    Vector<DefinePair> defines;
    Text state;
    unsigned char flags[8];
    Shared textures[16];
    Pass passes[6];
};
static_assert(sizeof(Material)==0x528 && offsetof(Material,passes)==0xf0);
inline U services[16],pool[11],sheet[7],shaders,resources=P(pool);
inline Vector<U> stages[22];
inline U samplers[22];
inline std::deque<Sheet> sheets;
inline U __thiscall Resources(void*) { return P(&resources); }
inline U __thiscall Library(void*) { return P(&shaders); }
inline Shared* __thiscall Request(void* self,Shared* out,const char* path,U watcher,U fallback) {
    Check(self==&resources && !watcher && (fallback&255)==1);
    sheets.push_back({sheet,LoadPath(path)});
    *out={&sheets.back(),nullptr};
    return out;
}
inline Shared* __thiscall GetSheet(Sheet* self,Shared* out) {
    Resolve(self->id);
    *out={self,nullptr};
    return out;
}
inline int __stdcall Compile(U lib,Text* file,Text* name,Vector<DefinePair>* defs,
                             Text* state,U type,U a,U b) {
    Check(lib==P(&shaders));
    alpha=false;
    for (auto* d=defs->begin;d!=defs->end;++d) Define(d->name.c_str(),d->value.c_str());
    return Program(file->c_str(),name->c_str(),state->c_str(),type,a&255,b&255);
}
inline Sample* __thiscall Bind(void* id,U lib,Sample* out,Text* name,Text* sampler) {
    Check(lib==P(&shaders));
    auto i=Binding(int(P(id)),name->c_str(),sampler->c_str());
    auto* s=stageWords[i];
    stages[i]={0,s,s+StageCount(i,serial),s+2};
    *out={stages+i,samplers+i};
    return out;
}
inline bool __stdcall Blend(U lib) { Check(lib==P(&shaders));return blend; }
inline bool __thiscall Alpha(void* id) { return Test(int(P(id))); }
template<class Fn> inline U Address(Fn f) { return P(reinterpret_cast<void*>(f)); }
inline void Install() {
    *reinterpret_cast<U*>(0x18f9760)=P(services);
    services[14]=Address(Resources);
    services[15]=Address(Library);
    pool[10]=Address(Request);
    sheet[5]=Address(GetSheet);
    HookJump(0x460900,reinterpret_cast<void*>(Compile));
    HookJump(0x460f20,reinterpret_cast<void*>(Bind));
    HookJump(0x461650,reinterpret_cast<void*>(Blend));
    HookJump(0x4616a0,reinterpret_cast<void*>(Alpha));
}
inline void Trace(const Material& m) {
    for (unsigned i=0;i<5;++i) Print(U(m.flags[i]));
    for (auto& tex:m.textures) Print(tex.sheet?tex.sheet->id:0u);
    for (auto& pass:m.passes) {
        Print(U(pass.program));
        if (pass.program!=-1) for (U i=0;i<22;++i)
            Check(pass.slots[i].stages==stages+i && pass.slots[i].sampler==samplers+i);
    }
}
} // namespace terraingpu
