#include "orig32.h"
#include "../movietimer_fixture.h"

namespace movietimer {
static U __stdcall GetFrequency(Wide* out) { *out=Frequency(); return 1; }
static U __stdcall GetTime(Wide* out) { *out=Now(); return 1; }
static U __stdcall Thread() { return 567; }
static U __stdcall Affinity(U h,U mask) { Check(h==567 && !mask); return 0; }
static int __cdecl Elapsed(const char* fmt,double value) {
    Check(!std::strcmp(fmt,"Elapse Time = %f\n"));
    return std::printf(fmt,value);
}
static void __cdecl Release(U* p,U size) { Check(!p[1] && p[0]==0x139c784 && size==0x38); }
struct Original {
    U data[14]={0x139c7bc,1};
    U p=P(data),raw=Call(0xa714a0);
    ~Original() { Call(0xa70680,{0,p}); }
    void RawStart() { Call(0xa71560,{0,raw}); }
    void RawStop() { Call(0xa715a0,{0,raw}); }
    void RawTime() {
        Wide n=0,f=0;
        Call(0xa71690,{0,raw},{P(&n),P(&f)});
        Query(n,f);
        Milli(CallF(0xa715e0,{0,raw}));
    }
    void RawPrint() { Call(0xa71670,{0,raw}); }
    void RawClose() { Call(0xa71550,{0,raw}); }
    void Pause(U mode) { Call(0xa70730,{0,p},{mode}); }
    void Start() { Call(0xa706c0,{0,p}); }
    void Stop() { Call(0xa706f0,{0,p}); }
    void Time() {
        Wide n=0,f=0;
        Call(0xa706b0,{0,p});
        Call(0xa70790,{0,p},{P(&n),P(&f)});
        Query(n,f);
    }
};
static void Prepare() {
    SetImport(0x10c5468,reinterpret_cast<void*>(GetFrequency));
    SetImport(0x10c5464,reinterpret_cast<void*>(GetTime));
    SetImport(0x10c5574,reinterpret_cast<void*>(Thread));
    SetImport(0x10c5578,reinterpret_cast<void*>(Affinity));
    HookJump(0xf02aef,reinterpret_cast<void*>(Elapsed));
    HookJump(0xf4067c,reinterpret_cast<void*>(Release));
    for (U entry:{0xa70580u,0xa705c0u,0xa71480u}) {
        U base=0;
        Check(Call(entry,{0,P(&base)},{0})==P(&base));
        Check(base==(entry==0xa71480?0x139c8c0u:0x139c784u));
    }
}
}
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    movietimer::Prepare();
    return movietimer::Run<movietimer::Original>(argc,argv);
}
