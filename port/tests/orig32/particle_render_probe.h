#pragma once
#include "engine_stats.h"
#include "../particle_render_fixture.h"

namespace render32 {
using namespace rendertest;
using stats32::Text;
using stats32::Vector;

struct Def { Text name,value; };
struct Object { U* vt; U id; };
struct Control { U vt,strong,weak; };
struct Shared { Object* ptr; Control* control; };
struct Texture { U vt,count,data[7]; Shared cached; };
struct Particle {
    float values[28];
    Texture* textures[3];
    int features,unused,blend,depth;
    bool drag,distortion;
};
struct Trail {
    float values[18],order,parameter;
    Texture* textures[2];
    int blend;
};
struct Beam {
    float values[44];
    Texture* textures[2];
    float parameters[2],repeat;
    int blend;
    bool separate;
};
static_assert(sizeof(Texture)==0x2c && sizeof(Particle)==0x90 && sizeof(Trail)==0x5c && sizeof(Beam)==0xcc);

inline U deviceSlots[24],resourceSlots[26],sheetSlots[11],surfaceSlots[6],nativeSlots[7];
inline U rendererSlots[57],shader,format;
inline U renderer=P(rendererSlots),resources=P(resourceSlots);
inline Object vertices{sheetSlots,1},indices{sheetSlots,2},surfaces[5],natives[5],target{nativeSlots,7};
inline Control controls[5];
inline Texture textures[5];
inline Texture* tex[5];
inline Vector<U> registers[4];
inline U samplers[4];
inline U& Word(U address) { return *reinterpret_cast<U*>(address); }
template<class F> inline U Address(F f) { return P(reinterpret_cast<void*>(f)); }

inline U __cdecl Device() { return 0x18f9760; }
inline U __thiscall Resources(void*) { return P(&resources); }
inline U __thiscall Library(void*) { return P(&shader); }
inline U __thiscall Renderer(void*) { return P(&renderer); }
inline bool __thiscall IsReady(Object* s) { return Ready(s->id); }
inline Shared* __thiscall GetTexture(Object* s,Shared* out) {
    *out={natives+s->id,nullptr};
    return out;
}
inline Shared* __thiscall GetTarget(Object*,Shared* out) {
    *out={&target,nullptr};
    return out;
}
inline void __thiscall BindTexture(Object* t,U stage) { Bind(t->id,stage); }
inline void __thiscall ClearTexture(void*,U stage) { Bind(0,stage); }
inline int __stdcall CompileProgram(U library,Text*,Text* name,Vector<Def>*,Text* state,U type,U,U) {
    Require(library==P(&shader));
    return Compile(name->c_str(),state->c_str(),type);
}
inline U* __thiscall GetBinding(void* program,U library,U* out,Text* name,Text* sampler) {
    Require(library==P(&shader));
    auto i=Binding(int(P(program)),name->c_str(),sampler->c_str());
    auto* data=stages[i].data();
    registers[i]={0,data,data+stages[i].size(),data+stages[i].size()};
    samplers[i]=11+i;
    out[0]=P(registers+i);
    out[1]=P(samplers+i);
    return out;
}
inline void __stdcall Apply(U library,int id) { Require(library==P(&shader)); Program(id); }
inline void __stdcall SetSampler(U slot,const U* sampler) { Sampler(slot,*sampler); }
inline void __thiscall DrawIndexed(void*,U* c) {
    Require(c[0]==0x13a6cc4);
    Draw(c[1],c[2],c[3],c[4],c[5],int(c[6]));
}
inline U* __thiscall GetFormat(void*,U type) { Format(type); return &format; }
inline Object* __thiscall CreateSheet(void*,U usage,U count,U* layout) {
    Require(layout==&format);
    Created(usage,count);
    return &vertices;
}
inline void __thiscall Destroy(Object* v,U flag) { Require(v==&vertices && flag==1); Deleted(); }
inline Object* __thiscall Stream(Object* v,U i) { Require(!i); return v; }
inline void* __thiscall Map(Object*,U first,U count,U append,U discard) {
    return Lock(first,count,(append&255)!=0,(discard&255)!=0);
}
inline void __thiscall Unmap(Object*) { Unlock(); }
inline void __thiscall SetGeometry(Object* v) { Geometry(v->id,true); }
inline void __thiscall ClearGeometry(Object* v) { Geometry(v->id,false); }

inline void Start() {
    HookJump(0x4332a0,reinterpret_cast<void*>(Device));
    HookJump(0x460900,reinterpret_cast<void*>(CompileProgram));
    HookJump(0x460f20,reinterpret_cast<void*>(GetBinding));
    HookJump(0x4612a0,reinterpret_cast<void*>(Apply));
    HookJump(0x4613e0,reinterpret_cast<void*>(SetSampler));
    Word(0x1937314)|=1;
    Word(0x18f9760)=P(deviceSlots);
    Word(0x18f3238)=P(&renderer);
    Word(0x18ccb04)=P(&indices);
    deviceSlots[1]=Address(Renderer);
    deviceSlots[14]=Address(Resources);
    deviceSlots[15]=Address(Library);
    deviceSlots[21]=0x4324f0;
    deviceSlots[22]=0x432520;
    rendererSlots[44]=Address(ClearTexture);
    rendererSlots[56]=Address(DrawIndexed);
    resourceSlots[5]=Address(GetFormat);
    resourceSlots[6]=Address(CreateSheet);
    sheetSlots[0]=Address(Destroy);
    sheetSlots[2]=Address(Map);
    sheetSlots[3]=Address(Unmap);
    sheetSlots[8]=Address(Stream);
    sheetSlots[9]=Address(SetGeometry);
    sheetSlots[10]=Address(ClearGeometry);
    surfaceSlots[2]=Address(GetTarget);
    surfaceSlots[4]=Address(IsReady);
    surfaceSlots[5]=Address(GetTexture);
    nativeSlots[2]=nativeSlots[6]=Address(BindTexture);
    for (U i=1;i<5;++i) {
        surfaces[i]={surfaceSlots,i};
        natives[i]={nativeSlots,i};
        controls[i]={0,1,1};
        textures[i].cached={surfaces+i,controls+i};
        textures[i].count=1;
        tex[i]=textures+i;
    }
}
inline void Verify() {
    for (unsigned i=1;i<5;++i) Require(controls[i].strong==1 && textures[i].count==1);
    Require(!locked && !Word(0x18f976c) && !Word(0x18f9770));
}
} // namespace render32
