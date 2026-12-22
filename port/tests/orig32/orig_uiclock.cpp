#include "script_state.h"
#include "../uiclock_fixture.h"

namespace uiclock {
static U& W(U p) { return *reinterpret_cast<U*>(p); }
struct Original {
    script32::State vm;
    U view[0x480/4]{};
    Original() {
        W(0x18ca63c)=P(view);
        W(0x18f9c50)=1;
        HookJump(0xbbb800,reinterpret_cast<void*>(std::realloc));
        HookJump(0x4cfbb0,reinterpret_cast<void*>(Elapsed));
        for (U f:{0x1066560,0x108b350,0x108b360,0x108b370,0x108b380,0x108b390}) Call(f);
        for (U p=W(0x1528298);p;p=W(p+16))
            std::printf("%s %s %s\n",reinterpret_cast<char*>(W(p+4)),reinterpret_cast<char*>(W(p+8)),
                                     reinterpret_cast<char*>(W(p+12)));
        Call(0x500e80,{0x1528294,0,0,0,0,P(vm.wrapper)});
        U temp=P(std::malloc(16));
        Call(0xa3a790,{0,P(&temp)});
    }
    ~Original() { W(0x18ca63c)=0; }
    std::int64_t Span(int h,int m,int s,int ms) {
        std::int64_t value=0;
        Check(Call(0xa3a850,{0,P(&value)},{U(h),U(m),U(s),U(ms)})==P(&value));
        std::int64_t scaled=h;
        for (int n:{60,60,1000}) Check(Call(0xa3a800,{0,P(&scaled)},{U(n)})==P(&scaled));
        Check(scaled+std::int64_t(m)*60000+std::int64_t(s)*1000+ms==value);
        return value;
    }
    U ReadNumber(const char* name) {
        U L=vm.Get();
        Call(0x46f8c0,{},{L,P(name)});
        U bits=W(W(L+0x20)-4);
        Call(0x426690,{},{L,1});
        return bits;
    }
    void Run(Trial t) {
        view[0x474/4]=U(t.Tick());
        view[0x47c/4]=Bits(t.Fraction());
        U L=vm.Get();
        Call(0xecf870,{},{L,P("arg")});
        U slot=W(L+0x20);
        W(slot)=3;
        W(slot+4)=Bits(t.Input());
        W(L+0x20)=slot+8;
        Call(0x4709a0,{},{L,U(-10002)});
        Check(!vm.Run(script) && !vm.Top());
        std::printf("%08x %08x ",ReadNumber("game"),ReadNumber("system"));
        Call(0x46f8c0,{},{L,P("result")});
        std::puts(reinterpret_cast<const char*>(Call(0x41b060,{},{L,U(-1)})));
        Call(0x426690,{},{L,1});
    }
};
} // namespace uiclock
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return uiclock::Cases<uiclock::Original>(argc,argv);
}
