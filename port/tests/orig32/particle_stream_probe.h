#pragma once
#include "particle_render_probe.h"
#include "../particle_stream_fixture.h"

namespace stream32 {
using namespace render32;
namespace st=streamtest;

inline U galSlots[4],trailSlots[11];
inline Object gal[4],trailVertices{trailSlots,4},trailIndices{trailSlots,5};
inline Shared* __thiscall GetVertexFormat(void*,Shared* out,U type) {
    Require(type==9);
    Format(type);
    *out={gal,nullptr};
    return out;
}
inline Shared* __thiscall CreateVertexBuffer(void*,Shared* out,U* c) {
    auto id=c[1]-1;
    Require(id==1 || id==2);
    st::Buffer(id,c[3],c[4],c[2]);
    *out={gal+id,nullptr};
    return out;
}
inline Shared* __thiscall CreateIndexBuffer(void*,Shared* out,U* c) {
    st::Buffer(3,c[2],2,c[3]);
    *out={gal+3,nullptr};
    return out;
}
inline void* __thiscall MapGAL(Object* o,U first,U count,U flags) {
    return st::Map(o->id,first,count,flags);
}
inline void __thiscall UnmapStream(Object* o) { st::Unmap(o->id); }
inline bool __thiscall SetLayout(void*,Shared f) { Require(f.ptr==gal); return true; }
inline void __thiscall SetVertex(void*,U stream,Shared v,U frequency,U first) {
    Require(v.ptr==gal+stream+1);
    st::Stream(stream,frequency,first);
}
inline void __thiscall SetIndex(void*,Shared i) { Require(i.ptr==gal+3); }

inline Object* __thiscall CreateVertices(void* r,U usage,U count,U* layout) {
    if (count!=400) return CreateSheet(r,usage,count,layout);
    Require(layout==&format);
    Created(usage,count);
    return &trailVertices;
}
inline Object* __thiscall CreateIndices(void*,U usage,U count) {
    Require(!usage && count==st::IndexCount);
    return &trailIndices;
}
inline U __thiscall GetCount(Object* o) { return o->id==5 ? st::IndexCount : 400; }
inline void* __thiscall MapTrail(Object* o,U first,U count,U append,U discard) {
    return st::Map(o->id,first,count,st::Flags(append&255,discard&255));
}
inline void __thiscall DestroyTrail(Object* o,U flag) {
    Require(flag==1);
    st::TrailDeleted(o->id);
}
inline void Start() {
    render32::Start();
    for (U i=0;i<4;++i) gal[i]={galSlots,i};
    galSlots[2]=Address(MapGAL);
    galSlots[3]=Address(UnmapStream);
    rendererSlots[14]=Address(GetVertexFormat);
    rendererSlots[15]=Address(CreateVertexBuffer);
    rendererSlots[16]=Address(CreateIndexBuffer);
    rendererSlots[46]=Address(SetLayout);
    rendererSlots[47]=Address(SetVertex);
    rendererSlots[48]=Address(SetIndex);
    resourceSlots[6]=Address(CreateVertices);
    resourceSlots[7]=Address(CreateIndices);
    trailSlots[0]=Address(DestroyTrail);
    trailSlots[2]=Address(MapTrail);
    trailSlots[3]=Address(UnmapStream);
    trailSlots[5]=Address(GetCount);
    trailSlots[7]=Address(MapTrail);
    // The stream shares its object with the sheet. +0x20 returns a stream
    // for vertex sheets and unlocks index sheets.
    trailSlots[8]=Address(Stream);
    trailSlots[9]=Address(SetGeometry);
    trailSlots[10]=Address(ClearGeometry);
    static U indexSlots[11];
    std::copy(trailSlots,trailSlots+11,indexSlots);
    indexSlots[8]=Address(UnmapStream);
    trailIndices.vt=indexSlots;
}
inline void ResetIndices() {
    Call(0x109acb0);
    Word(0x18cd428)=0;
}
inline void Stop() {
    ResetIndices();
    Require(!st::active);
    Verify();
}
} // namespace stream32
