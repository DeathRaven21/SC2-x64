#include "d3dsheets_probe.h"
#include "../particlebuf_fixture.h"

namespace particles {
static void* __thiscall Lock(sheets::Resource* r,U first,U bytes,U flags) {
    return Map(r->id,first,bytes,flags);
}
static void __thiscall Unlock(sheets::Resource* r) { Unmap(r->id); }
static U __cdecl Device() { return P(device_test::device); }

void Test(const Case& c) {
    U first[]{c.capacity,c.offset},second[]{c.n,~c.offset};
    Call(0x4bb310,{P(first),P(second)});
    Call(0x4bb310,{P(first),P(first)});
    Check(first[1]==~c.offset && second[1]==c.offset);
    U x=c.capacity,y=c.n;
    Call(0x4bb330,{P(&x),P(&y)});
    Trace('S',first[0],second[0],x,y);
    U buffer[11]{};
    auto b=P(buffer);
    Call(0x4babd0,{b,c.capacity});
    Check(buffer[0]==0x134550c);
    Trace('C',Call(0x4bad70,{b}));
    auto draw=[&]() { Call(0x4bae10,{0,b},{U(c.first),U(c.count)}); };
    auto unlock=[&]() { Call(0x4badf0,{0,0,0,0,b}); };
    switch (c.action) {
    case 0: draw(); break;
    case 1: unlock(); break;
    case 2: Trace('G',Call(0x4baf90,{},{b})&255); break;
    default: break;
    }
    Trace('A',Call(0x4bad80,{c.n,0,0,0,0,b})!=0);
    unlock();
    Trace('B',Call(0x4badb0,{c.n,c.offset},{b})!=0);
    unlock();
    draw();
    if (c.action&1) {
        Call(0x4bad40,{0,0,0,0,b});
        Check(!buffer[10]);
        sheets::CheckReferences();
        draw();
    }
    Check(sheets::Virtual(b,0,{0})==b);
    sheets::CheckReferences();
}
} // namespace particles

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    sheets::Start();
    HookJump(0x4332a0,reinterpret_cast<void*>(particles::Device));
    sheets::bufferSlots[2]=device_test::Address(particles::Lock);
    sheets::bufferSlots[3]=device_test::Address(particles::Unlock);
    int result=particles::Run(argc,argv);
    sheets::Stop();
    return result;
}
