#pragma once
#include "orig32.h"
#include <windows.h>
#include "../cd3d_fixture.h"

namespace device_test {
struct Control { U vt, count, weak; };
struct Ref { void* ptr; Control* control; };
struct Sheet { U* vt; U id, count; };
struct Output {
    U vt;
    Ref cube;
    U face;
    Ref colors[2], depth;
    U x,y,z;
};
struct Context {
    U header[10];
    U (*first)[38];
    U (*last)[38];
    U (*end)[38];
};
struct CursorContext { U vt; int x, y; Ref image; };
static U slots[61]{};
static U renderer[14]{P(slots)};
static U device[0x290/4]{0x133fb7c};
static U heads[2][38]{};
static Context context{{},heads,heads+2,heads+2};
static Sheet sheets[10]{};
static Control objects[10], resources[10];
static U labels[10]{};
static U sheetSlots[11];
static U geometrySlots[11];
static U Slot(U offset) { return reinterpret_cast<U*>(device[0])[offset/4]; }
static U CallDevice(U offset, std::initializer_list<U> args = {}) { return Call(Slot(offset),{0,P(device)},args); }
static uint8_t& Flag(U offset) { return reinterpret_cast<uint8_t*>(device)[offset]; }
static Ref& Stored(U offset) { return *reinterpret_cast<Ref*>(device + offset/4); }
static U Id(Ref ref) { return ref.ptr ? *static_cast<U*>(ref.ptr) : 0; }
static Ref Retain(Ref r) { if (r.control) ++r.control->count; return r; }
static void Drop(Ref& r, U fn) { Call(fn,{0,P(&r)}); r = {}; }
static Ref SheetRef(U i) { return i ? Ref{&sheets[i],&objects[i]} : Ref{}; }
static Ref* __thiscall GetSurface(Sheet* s, Ref* result) {
    U i = s->id;
    Trace((i<=2 || i==5) ? 'c' : 'd',i);
    *result = Retain({labels+i,resources+i});
    return result;
}
static Ref* __thiscall GetImage(Sheet* s, Ref* result) {
    U i = s->id;
    Trace('t',i);
    *result = i != 8 ? Retain({labels+i,resources+i}) : Ref{};
    return result;
}
static U __thiscall Count(Sheet* s) { Trace('n',s->id); return s->count; }
static void __thiscall Bind(Sheet* s) { Trace('b',s->id); }
static void __thiscall Unbind(Sheet* s) { Trace('u',s->id); }

static Context* __thiscall GetContext(void*) { return &context; }
static U __thiscall ThreadId(void*) { return ownThread ? GetCurrentThreadId() : 0; }
static void __thiscall Begin(void*) { Trace('B'); }
static void __thiscall End(void*) { Trace('E'); }
static void __thiscall ClearFrame(void*, bool c, bool d, bool s, U argb, float z, U mask) {
    Clear(c,d,s,argb,z,mask);
}
static void __thiscall SetOutput(void*, const Output* out) {
    Check(out->vt == 0x133f82c);
    // 0xb99580 does not initialize the x86 stack word at +0x30.
    Trace('O',Id(out->colors[0]),Id(out->colors[1]),Id(out->depth),out->x,out->y);
}
static void __thiscall Apply(void*) { Trace('A'); }
static void __thiscall Show(void*, bool visible) { Trace('S',visible); }
static void __thiscall Set(void*, CursorContext* c) {
    Trace('K',c->x,c->y,Id(c->image),c->image.control->count);
}
static void __thiscall GetViewport(void*, View* v) { ReadView(*v); }
static void __thiscall SetViewport(void*, View* v) { WriteView(*v); }
static void __thiscall Unset(void*, U i) { Trace('U',i); }
static void __thiscall Raw(void*, U* c) {
    Check(c[0]==0x13a6cbc);
    Trace('D',c[1],c[2],c[3]);
}
static void __thiscall Indexed(void*, U* c) {
    Check(c[0]==0x13a6cc4);
    Draw('I',c[1],c[2],c[3],c[4],c[5],c[6]);
}
static void __thiscall SlotE8(void*, U* d, U a, U b, U c) {
    Draw('X',d[1],d[2],d[3],d[4],d[5],d[6]);
    Trace('x',a,b,c);
}
static void __thiscall ColorWrite(void*,bool color,bool alpha) { Trace('W',color,alpha); }
static void __thiscall Readback(void*,Ref* a,Ref* b) { Trace('R',Id(*a),Id(*b)); }
static void __thiscall Stretch(void*,Ref* a,Ref* b,const RECT* from,const RECT* to,bool linear) {
    Copy('H',Id(*a),Id(*b),from,to,linear);
}
static void __thiscall CopyTexture(void*,Ref* a,Ref* b,const RECT* from,const RECT* to) {
    Copy('T',Id(*a),Id(*b),from,to,false);
}
static void __thiscall Update(void*,Ref* a,Ref* b) { Trace('P',Id(*a),Id(*b)); }

template<class Fn> static U Address(Fn f) { return P(reinterpret_cast<const void*>(f)); }
static void Prepare() {
    SetImport(0x10c5588,reinterpret_cast<void*>(&GetCurrentThreadId));
    *reinterpret_cast<U*>(0x18f3238) = 0;
    Flag(0x1c) = 1;
    device[0x27c/4] = 0x13a6cac;
}
static void Initialize() {
    *reinterpret_cast<U*>(0x18f3238) = P(renderer);
    Check(CallDevice(4)==P(renderer));
    sheetSlots[2] = Address(GetSurface);
    sheetSlots[5] = Address(GetImage);
    geometrySlots[5] = Address(Count);
    geometrySlots[9] = Address(Bind);
    geometrySlots[10] = Address(Unbind);
    slots[0x08/4]=Address(GetContext);
    slots[0x0c/4]=Address(ThreadId);
    slots[0x48/4]=Address(Readback);
    slots[0x4c/4]=Address(Stretch);
    slots[0x50/4]=Address(CopyTexture);
    slots[0x54/4]=Address(Update);
    slots[0x80/4]=Address(Begin);
    slots[0x84/4]=Address(End);
    slots[0x8c/4]=Address(Set);
    slots[0x90/4]=Address(Apply);
    slots[0x94/4]=Address(Show);
    slots[0x98/4]=Address(SetViewport);
    slots[0x9c/4]=Address(GetViewport);
    slots[0xa0/4]=Address(SetOutput);
    slots[0xa8/4]=Address(ClearFrame);
    slots[0xc4/4]=Address(Unset);
    slots[0xd4/4]=Address(ColorWrite);
    slots[0xe0/4]=Address(Indexed);
    slots[0xe4/4]=Address(Raw);
    slots[0xe8/4]=Address(SlotE8);
    for (U i=1; i<=9; ++i) {
        resources[i] = objects[i] = {0,1,1};
        labels[i] = i;
        sheets[i] = {sheetSlots,i,0};
    }
    for (U i=0; i<2; ++i) {
        Stored(0x238+8*i) = SheetRef(i+1);
        Stored(0x248+8*i) = SheetRef(i+3);
    }
    Stored(0x268) = SheetRef(5);
    Stored(0x270) = SheetRef(6);
}
static inline void Finish() {
    for (U fn : {0x432ea0u,0x432f30u,0x432f70u,0x433070u,0x4330b0u,0x433230u}) {
        auto ref = Retain(SheetRef(7));
        Call(fn,{P(&ref),P(&ref)});
        Check(objects[7].count == 1);
    }
    Output out{};
    Call(0xb99510,{0,P(&out)});
    Call(0x4331f0,{0,P(&out)},{0});
    Drop(Stored(0x288),0x432e60);
    Drop(Stored(0x258),0x432ea0);
    Drop(Stored(0x260),0x432f70);
    for (U i = 1; i <= 9; ++i) Check(resources[i].count==1 && objects[i].count==1);
    *reinterpret_cast<U*>(0x18f3238) = 0;
}
} // namespace device_test
