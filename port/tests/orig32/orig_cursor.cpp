#include "orig32.h"
#include "../cursor_fixture.h"

static U control[]{0,1,1};
static TextureLock* __thiscall Lock(void*,TextureLock* out,U level,Rect2i* area,U flags) {
    *out=LockSource(level,*area,flags,control[1]);
    return out;
}
static bool __thiscall Unlock(void*,TextureLock lock) { return UnlockSource(lock); }
static void Apply(CursorContext::Point p,int i) {
    U vt[]{0,0,P((void*)Lock),0,P((void*)Unlock)};
    U t[]{P(vt)};
    U dev[0x13c/4]{0x13a79b4};
    U cursor=P(dev+0x130/4);
    U ctx[]{0,U(p.x),U(p.y),P(t),P(control)};
    Call(0xbaf5f0,{cursor});
    Call(0xbb1ee0,{0,P(dev)},{P(ctx)});
    Call(0xbb1f00,{0,P(dev)});
    Call(0xbb1f10,{0,P(dev)},{U(i&1)});
    if (i&2) {
        ctx[1]=p.y;
        ctx[2]=p.x;
        Call(0xbaf690,{0,0,0,0,cursor,P(ctx)});
    }
    if (i&4) Call(0xbaf700,{0,0,0,0,cursor});
    Call(0xbaf730,{cursor});
    Call(0xbaf740,{},{U(bool(i&8))});
    Check(control[1]==1);
    if (i&16) Call(0xbaf660,{0,cursor});
    else Call(0xbaf600,{0,cursor},{0});
    Check(dev[0x134/4]==0 && dev[0x138/4]==0);
}
#include "../cursor_script.inc"
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    SetImport(0x10c58dc,(void*)Set);
    SetImport(0x10c588c,(void*)Destroy);
    SetImport(0x10c5884,(void*)Show);
    SetImport(0x10c5880,(void*)Acquire);
    SetImport(0x10c5888,(void*)Drop);
    SetImport(0x10c5214,(void*)MakeDib);
    SetImport(0x10c51e8,(void*)Mask);
    SetImport(0x10c587c,(void*)MakeCursor);
    SetImport(0x10c51f8,(void*)Remove);
    return Run(argc>1 ? std::atoi(argv[1]) : 10);
}
