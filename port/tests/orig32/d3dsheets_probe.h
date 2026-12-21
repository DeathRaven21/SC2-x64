#pragma once
#include "cd3d_probe.h"
#include "../d3dsheets_fixture.h"

namespace sheets {
using device_test::Control;
using device_test::Ref;
using device_test::Retain;
using device_test::Address;
using device_test::device;

struct Resource {
    U vt, id;
    U ctx[6];
    Control control;
};
static U bufferSlots[4];
static Resource objects[5*MaxStreams+16];
static U formatData[6];
static Control fmtControl;
static U __thiscall GetContext(Resource* r) { return P(r->ctx); }
static void* __thiscall Lock(Resource* r,U first,U n,U flags) { return Map(r->id,first,n,flags); }
static void __thiscall Unlock(Resource* r) { Trace('U',r->id); }
static Ref* __thiscall VertexFormat(void*,Ref* out,U type) {
    Trace('F',type);
    formatData[1]=type;
    formatData[3]=P(strides);
    formatData[4]=formatData[5]=P(strides+numStreams);
    *out=Retain({formatData,&fmtControl});
    return out;
}
static Ref* Assign(Ref* out,U* c,U words) {
    Check(nextId<std::size(objects));
    auto& r=objects[nextId];
    r.vt=P(bufferSlots);
    r.id=nextId;
    r.control={0,1,1};
    std::memcpy(r.ctx,c,words*4);
    *out=Retain({&r,&r.control});
    return out;
}
static Ref* __thiscall IndexBuffer(void*,Ref* out,U* c) {
    if (Allocate('I',c[1],c[2],2,c[3],c[4]&255)) return Assign(out,c,5);
    *out={};
    return out;
}
static Ref* __thiscall VertexBuffer(void*,Ref* out,U* c) {
    if (Allocate('V',c[1],c[3],c[4],c[2],c[5]&255)) return Assign(out,c,6);
    *out={};
    return out;
}
static U Id(Ref r) { return r.ptr ? static_cast<Resource*>(r.ptr)->id : 0; }
static void Consume(Ref r) {
    if (r.control) { Check(r.control->count>1); --r.control->count; }
}
static bool __thiscall Layout(void*,Ref r) {
    Trace('f',static_cast<U*>(r.ptr)[1]);
    Consume(r);
    return true;
}
static void __thiscall SetVertex(void*,U stream,Ref r,U freq,U start) {
    Trace('v',stream,sheets::Id(r),freq,start);
    Consume(r);
}
static void __thiscall SetIndex(void*,Ref r) {
    Trace('i',sheets::Id(r));
    Consume(r);
}
static U Virtual(U self,U slot,std::initializer_list<U> args={}) {
    U vt=*reinterpret_cast<U*>(self);
    return Call(*reinterpret_cast<U*>(vt+slot),{0,self},args);
}
static void Start() {
    device_test::Prepare();
    device_test::Initialize();
    fmtControl={0,1,1};
    bufferSlots[1]=Address(GetContext);
    bufferSlots[2]=Address(Lock);
    bufferSlots[3]=Address(Unlock);
    using device_test::slots;
    slots[0x38/4]=Address(VertexFormat);
    slots[0x3c/4]=Address(VertexBuffer);
    slots[0x40/4]=Address(IndexBuffer);
    slots[0xb8/4]=Address(Layout);
    slots[0xbc/4]=Address(SetVertex);
    slots[0xc0/4]=Address(SetIndex);
}
static void CheckReferences() {
    Check(fmtControl.count==1);
    for (U i=1; i<=nextId; ++i) Check(objects[i].control.count==1);
}
static void Stop() { device_test::Finish(); }
} // namespace sheets
