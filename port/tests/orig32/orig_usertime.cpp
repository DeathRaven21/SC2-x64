#include "script_state.h"
#include "../usertime_fixture.h"

namespace usertime {
static U& Word(U p) { return *reinterpret_cast<U*>(p); }
struct Player {
    script32::State ui;
    U view[0x480/4]{};
    static int __stdcall Counter(std::int64_t* out) { *out=0;return 1; }
    Player() {
        Word(0x18ca63c)=P(view);
        Word(0x18f9c50)=0;
        Word(0x18ca790)=10000000;
        Word(0x18ca794)=0;
        Word(0x18ca78c)=Bits(1e-7f);
        SetImport(0x10c5464,reinterpret_cast<void*>(Counter));
        Call(0x411580,{seed,0,0x18cb2e8});
        for (U entry:{0x1066560,0x108e060,0x108e070,0x108e080,0x108e0d0}) Call(entry);
        Call(0x500e80,{0x1528294,0,0,0,0,P(ui.wrapper)});
    }
    ~Player() { Word(0x18ca63c)=0; }
    U Top() {
        U slot=Word(ui.Get()+0x20)-8;
        Check(Word(slot)==3);
        U value=Word(slot+4);
        Call(0x426690,{},{ui.Get(),1});
        return value;
    }
    U Read(const char* name) {
        Call(0x46f8c0,{},{ui.Get(),P(name)});
        return Top();
    }
    void Sample(Time t) {
        view[0x474/4]=U(t.Tick());
        view[0x47c/4]=Bits(t.Fraction());
        std::int64_t last=t.Last();
        std::memcpy(reinterpret_cast<void*>(0x18ca798),&last,sizeof last);
        Check(!ui.Run(probe) && !ui.Top());
        U time=CallSSE(0xa8c1a0,{P(view)});
        Check(Call(0xab3730,{P(ui.wrapper)})==1);
        U seconds=Top();
        Check(Call(0xab3810,{P(ui.wrapper)})==1);
        std::printf("%08x %08x %08x",time,seconds,Top());
    }
};
} // namespace usertime
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return usertime::Run<usertime::Player>(argc,argv);
}
