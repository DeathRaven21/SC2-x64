#include "cd3d_probe.h"
struct Point { float x,y,z; };
#include "../quadbuffers_fixture.h"

using namespace quadfixture;
using device_test::Address;
struct Object { U* vt; U id; };
static U resources[10],vertices[11],indices[11],streams[4],format;
static Object factory{resources,0},coords{streams,1},index{indices,2},points{streams,3},sheet{vertices,4};
static void __thiscall Delete(Object* obj,U flags) {
    if (flags!=1) std::abort();
    Trace('D',obj->id);
}
static Object* __thiscall Resources(void*) { return &factory; }
static U* __thiscall Format(Object*,U i) { Trace('F',i); return &format; }
static Object* __thiscall MakeStream(Object*,U usage,U slot,U count,U* f) {
    if (f!=&format) std::abort();
    Trace('S',usage,slot,count);
    return &coords;
}
static Object* __thiscall MakeSheet(Object*,U usage,U count,U* f,Object** bindings) {
    if (f!=&format || bindings[0] || bindings[1]!=&coords) std::abort();
    Trace('V',usage,count);
    return &sheet;
}
static Object* __thiscall MakeIndex(Object*,U usage,U count) {
    Trace('I',usage,count);
    return &index;
}
static Object* __thiscall Stream(Object*,U i) { Trace('G',i); return &points; }
static void* __thiscall Map(Object* obj,U first,U count,U noOverwrite,U discard) {
    // 0x4413d0 requests a count of quads and writes four vertices each.
    if (obj->id==1) {
        if (count!=maxQuads) std::abort();
        count*=4;
    }
    return Lock(obj->id,first,count,noOverwrite!=0,discard!=0);
}
static void __thiscall Unmap(Object* obj) { Unlock(obj->id); }
static U __thiscall Count(Object*) { Trace('C'); return maxQuads*6; }
static void __thiscall Bind(Object* obj) { Trace('b',obj->id); }
static void __thiscall Unbind(Object* obj) { Trace('u',obj->id); }
static U __cdecl Device() { return P(device_test::device); }

static void Setup() {
    // Base and deleting destructors restore the interface vtable.
    constexpr U tables[]{0x1340238,0x1340248,0x1340268,0x134027c,0x13402ac,0x1340208};
    for (U i=0;i<6;++i) {
        U slot=0;
        Call(0x441850+0x30*i,{0,P(&slot)});
        if (slot!=tables[i]) std::abort();
        slot=0;
        Call(0x441860+0x30*i,{0,P(&slot)},{0});
        if (slot!=tables[i]) std::abort();
    }
    device_test::Prepare();
    device_test::Initialize();
    HookJump(0x4332a0,reinterpret_cast<void*>(Device));
    static U vt[20];
    vt[0x38/4]=Address(Resources);
    vt[0x4c/4]=0x4325d0;
    device_test::device[0]=P(vt);
    resources[5]=Address(Format);
    resources[7]=Address(MakeIndex);
    resources[8]=Address(MakeStream);
    resources[9]=Address(MakeSheet);
    streams[0]=indices[0]=vertices[0]=Address(Delete);
    streams[2]=indices[7]=Address(Map);
    streams[3]=indices[8]=Address(Unmap);
    vertices[8]=Address(Stream);
    vertices[9]=indices[9]=Address(Bind);
    vertices[10]=indices[10]=Address(Unbind);
    indices[5]=Address(Count);
}
struct Owner {
    void Reset() { Call(0x4415e0); }
    ~Owner() {
        Reset();
        Call(0x441640,{0x18ccb00});
        *reinterpret_cast<U*>(0x18ccb00)=0;
    }
};
struct Batch {
    Object* vertices=nullptr;
    U max=0,capacity=0,count=0;
    Point* cursor=nullptr;
    explicit Batch(Owner&) {}
    ~Batch() { Call(0x4410d0,{0,0,0,0,P(this)}); }
    void Init(U n) { Call(0x4410a0,{n,P(this)}); }
    void LockBuffer() { Call(0x441110,{0,0,0,0,P(this)}); }
    void UnlockBuffer() { Call(0x441140,{0,0,0,0,P(this)}); }
    void Push(const Point (&p)[4]) { Call(0x441260,{P(p),P(this)}); }
    void Push(Point a,Point b,Point offset) {
        Point pair[]{a,b};
        Call(0x441170,{P(pair),P(this)},{floats::Bits(offset.x),floats::Bits(offset.y),floats::Bits(offset.z)});
    }
    void Draw(U n) { Call(0x441350,{0,0,0,0,P(this),n}); }
};
static void Pair(float x,float y) {
    UV a{x,y},b{};
    if (Call(0x440fe0,{0,P(&b)},{P(&a)})!=P(&b)) std::abort();
    floats::Print(float(CallF(0x441010,{0,P(&b)})));
    floats::Print(float(CallF(0x441000,{0,P(&b)})));
}
static void Finish() { device_test::Finish(); }
#include "../quadbuffers_script.inc"
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return Exercise(argc>1?std::atoi(argv[1]):500);
}
