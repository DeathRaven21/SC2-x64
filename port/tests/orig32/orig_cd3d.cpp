#include "cd3d_probe.h"

namespace device_test {
static void NoDevice() {
    Prepare();
    for (U slot : {0u,0xf0u,0xf4u,0xf8u,0xfcu}) CallDevice(slot);
    Call(0x431590);
    CallDevice(0x2c,{0});
    CallDevice(0x64,{1,0});
    CallDevice(0xec);
    Check(!(CallDevice(0x28,{0,0,0,0}) & 255));
    Trace('Z',bool(CallDevice(4)),CallDevice(0xc4),CallDevice(0x18,{0}),CallDevice(0x1c,{0}),
          CallDevice(0xc8)&255,Flag(0x1c));
}
static U Adapter(U i, U vendor, U id) {
    heads[i][3]=id;
    heads[i][4]=vendor;
    return CallDevice(8,{i});
}
static void Display(U i, U w, U h) {
    heads[i][6]=w; heads[i][7]=h;
    Pair size{};
    Check(CallDevice(0x20,{P(&size),i})==P(&size));
    float aspect = float(CallF(Slot(0x24),{0,P(device)},{i}));
    Trace('V',CallDevice(0x18,{i}),CallDevice(0x1c,{i}),size.x,size.y,floats::Bits(aspect),
          CallDevice(0xc4)==GetCurrentThreadId(),CallDevice(0xc8)&255);
}
static void Cursor(U i, int x, int y, bool visible) {
    Call(0x431590,{0,P(device)});
    CallDevice(0x2c,{visible});
    auto t = Retain(SheetRef(i ? i+6 : 0));
    U result = CallDevice(0x28,{U(x),U(y),P(t.ptr),P(t.control)}) & 255;
    Trace('k',Flag(0x1c),result,device[0x280/4],device[0x284/4],Id(Stored(0x288)));
}
static void Frame(View v,U i,U argb,float z,U mask,U flags) {
    CallDevice(0x34,{P(&v.x),P(&v.w),floats::Bits(v.lo),floats::Bits(v.hi)});
    View out{};
    CallDevice(0x30,{P(&out.x),P(&out.w),P(&out.lo),P(&out.hi)});
    Trace('G',out.x,out.y,out.w,out.h,floats::Bits(out.lo),floats::Bits(out.hi));
    CallDevice(0x64,{flags&1,(flags>>1)&1});
    CallDevice(0xe8,{(flags>>2)&1});
    Ref color{}, depth{};
    if (flags & 2) {
        CallDevice(0x80,{P(&color)});
        CallDevice(0x84,{P(&depth)});
    } else {
        CallDevice(0x68,{P(&color),i});
        CallDevice(0x6c,{P(&depth),i});
    }
    CallDevice(0x78,{P(&color)});
    CallDevice(0x7c,{P(&depth)});
    Drop(color,0x432ea0);
    Drop(depth,0x432f70);
    CallDevice(0x70,{P(&color)});
    CallDevice(0x74,{P(&depth)});
    U clear = (flags>>1)&1;
    if (flags & 4) CallDevice(0x90);
    CallDevice(0x8c,{i,clear,argb,floats::Bits(z),mask});
    CallDevice(0x88,{P(color.ptr),P(depth.ptr),!clear,argb,floats::Bits(z),mask});
    CallDevice(0x98,{i,!clear,argb,floats::Bits(z),mask});
    CallDevice(0x94,{P(color.ptr),P(depth.ptr),clear,argb,floats::Bits(z),mask});
    CallDevice(0x90);
    Trace('F',Flag(0x14),Flag(0x20));
    CallDevice(0x9c);
    CallDevice(0x9c);
    CallDevice(0xec);
    Trace('f',Flag(0x20));
    Drop(depth,0x432f70);
    Drop(color,0x432ea0);
}
static void Draws(const Batch& b) {
    Sheet vertices{geometrySlots,1,b.vertices}, indices{geometrySlots,2,b.indices};
    U v[]{P(&vertices),b.base,b.first,b.last};
    U i[]{P(&indices),b.index,b.indices};
    auto t = P(&b.topology);
    Check(CallDevice(0x50,{P(v),t}) & 255);
    CallDevice(0x54,{P(&vertices),P(&indices)});
    Check(device[3]==P(&vertices) && device[4]==P(&indices));
    Check(CallDevice(0x44,{b.vertices,b.base,b.indices,b.index,t}) & 255);
    CallDevice(0x58);
    Check(!device[3] && !device[4]);
    Check(CallDevice(0x4c,{P(v),P(i),t}) & 255);
    Check(CallDevice(0x48,{P(&vertices),P(&indices),t}) & 255);
    Check(CallDevice(0x60,{t,b.vertices,b.indices,b.a,b.b,b.c}) & 255);
    Check(CallDevice(0x5c,{t,b.base,b.vertices,b.index,b.indices,b.a,b.b,b.c}) & 255);
}
static void Transfers(const RECT* a,const RECT* b,bool linear) {
    Ref c{}, d{};
    CallDevice(0x68,{P(&c),0});
    CallDevice(0x68,{P(&d),1});
    auto x = SheetRef(7), y = SheetRef(9);
    CallDevice(0xcc,{P(&x),P(&y),P(a),P(b)});
    CallDevice(0xd0,{P(y.ptr),P(x.ptr),P(a),P(b)});
    CallDevice(0xd4,{P(&x),P(&y)});
    CallDevice(0xd8,{P(&c),P(&d),P(a),P(b),linear});
    CallDevice(0xdc,{P(d.ptr),P(c.ptr),P(a),P(b),!linear});
    CallDevice(0xe0,{P(&c),P(&y)});
    CallDevice(0xe4,{P(d.ptr),P(x.ptr)});
    Drop(c,0x432ea0);
    Drop(d,0x432ea0);
}
static void Counts() {
    for (U i = 1; i <= 9; ++i) floats::Print(objects[i].count);
    for (U i = 1; i <= 9; ++i) floats::Print(resources[i].count);
}
#include "../cd3d_script.inc"
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return device_test::Run(argc > 1 ? std::atoi(argv[1]) : 4096);
}
