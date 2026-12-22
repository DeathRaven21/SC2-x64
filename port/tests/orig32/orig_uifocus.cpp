#include "blueprint.h"
#include "driver_orders.h"
#include "../uifocus_fixture.h"

namespace uifocus {
using bvser32::Word;
static void __cdecl Log(const char* fmt,int index,int upper) {
    char text[256];
    std::snprintf(text,sizeof(text),fmt,index,upper);
    logged=text;
}
struct Original {
    script32::State vm;
    local32::Driver driver{0,0};
    U view[0x540/4]{},armies[4][0x200/4]{},slots[4]{P(armies),P(armies+1),P(armies+2),0};
    Original() {
        Word(0x18ca63c)=P(view);
        Word(0x18f0698)=driver.Address();
        view[0x408/4]=P(slots);
        view[0x40c/4]=P(slots+4);
        HookJump(0xb7d2b0,reinterpret_cast<void*>(Log));
        Call(0x5046e0);
        for (U f:{0x1066630,0x1066560,0x108b310,0x108b320,0x108b330,0x108b340}) Call(f);
        for (U p=Word(0x1528298);p;p=Word(p+16))
            std::printf("%s %s %s\n",reinterpret_cast<char*>(Word(p+4)),reinterpret_cast<char*>(Word(p+8)),
                                     reinterpret_cast<char*>(Word(p+12)));
        Call(0x500e80,{0x1528294,0,0,0,0,P(vm.wrapper)});
    }
    ~Original() { Word(0x18ca63c)=Word(0x18f0698)=0; }
    int Focus() const { return int(driver.memory[0xc8/4]); }
    std::string Run(Trial t) {
        view[0x4c0/4]=t.Focus();
        view[0x4b8/4]=t.Client();
        view[0x4c8/4]=t.Allow();
        view[0x530/4]=t.Debug();
        view[0x528/4]=Bits(t.Position(0));
        view[0x52c/4]=Bits(t.Position(1));
        // Hold an existing pending request so the real request path never
        // touches the clock or a worker event.
        driver.Set(1,0,1);
        driver.memory[0xc8/4]=U(-9);
        blueprint32::Run(vm,t.Script());
        return blueprint32::Result(vm);
    }
    U Read(const char* name) {
        U L=vm.Get();
        Call(0x46f8c0,{},{L,P(name)});
        Check(Word(Word(L+0x20)-8)==3);
        U bits=Word(Word(L+0x20)-4);
        Call(0x426690,{},{L,1});
        return bits;
    }
};
} // namespace uifocus
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return uifocus::Cases<uifocus::Original>(argc,argv);
}
