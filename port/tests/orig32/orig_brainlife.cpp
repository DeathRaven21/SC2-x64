#include "brain_life.h"
#include "../brainlife_fixture.h"

namespace brainlife {
using namespace aibrain32;
static void __cdecl Log(const char* format,...) { std::puts(format); }

static void Counts() {
    Show(taskcounts32::Count(0x632a40));
    Show(taskcounts32::Count(0x675c60));
    Show(taskcounts32::Count(0x4fbff0));
}

struct Original {
    script32::State vm;
    U sim[0xb00/4]{},army[0x310/4]{},vt[8]{};
    U brain[0xf8/4]{},argument=0;
    static U __thiscall GetSim(U p) { return Word(p+4); }
    static U __thiscall GetArgument(U p) { return Word(p+8); }
    static bool __thiscall IsHuman(U p) { return Word(p+12); }
    static void TracePersonality(U p) {
        Check(Word(p)==0x1366338);
        U ref[2]{};
        Call(0x672700,{0,p},{P(ref)});
        Check(ref[0]==p && ref[1]==0x18d7270);
        for (U o:{0x38,0x54}) Text(reinterpret_cast<stats32::Text*>(p+o)->c_str());
        for (U o=0x70;o<0x17c;o+=4) {
            if (o==0xe8 || o==0x138) {
                for (U q=Word(p+o+4);q!=Word(p+o+8);q+=28)
                    Text(reinterpret_cast<stats32::Text*>(q)->c_str());
                o+=12;
            } else Show(Word(p+o));
        }
    }
    static void Defaults() {
        U p[0x17c/4]{};
        Check(Call(0x672c50,{},{P(p)})==P(p) && !p[13]);
        TracePersonality(P(p));
        {
            Brain blank;
            Check(!blank.At(0x34) && !blank.At(0x3c) && !blank.At(0xcc));
            for (U i=0;i<6;++i) Check(!blank.At(0xdc+i*4));
            Counts();
        }
        Call(0x672eb0,{0,P(p)},{0});
        Counts();
        std::putchar('\n');
    }
    explicit Original(U i) {
        blueprint32::Run(vm,"i="+std::to_string(i)+"\n"+init);
        sim[0x8dc/4]=P(vm.wrapper);
        vt[1]=P(reinterpret_cast<void*>(GetSim));
        vt[2]=P(reinterpret_cast<void*>(IsHuman));
        vt[5]=P(reinterpret_cast<void*>(GetArgument));
        army[0]=P(vt);army[1]=P(sim);army[2]=P(Argument(i));army[3]=Human(i);
        brainlife32::Construct(P(brain),P(army));
        Check(brain[0]==0x1362c30 && brain[0x34/4]==P(army) && !brain[0x38/4]);
        Check(brain[0xcc/4]==P(sim) && !brain[0xd0/4] && !brain[0xd4/4] && !brain[0xd8/4]);
        Check(Word(brain[0x3c/4]+0x34)==P(sim));
    }
    void Trace() {
        for (U i=0;i<6;++i) {
            U s=brain[0xdc/4+i];
            Check(s && Word(s)==s && Word(s+4)==s && Word(s+8)==s+8 && Word(s+12)==s+8);
            Show(Word(s+16)&255);
            Call(0x408ec0,{0,s});
        }
        U p=brain[0x3c/4];
        Counts();
        TracePersonality(p);
        Show(vm.Top());
        if (vm.Top()) Call(0x426690,{},{vm.Get(),U(vm.Top())});
        Set(vm.Get(),brain+0x20/4,"brain");
        Set(vm.Get(),reinterpret_cast<U*>(p+0x20),"personality");
        Call(0x62c060,{0,0,0,0,P(brain)});
        Call(0x62c150,{P(brain)});
        blueprint32::Run(vm,"report()");
        Text(Result(vm).c_str());
    }
    void Destroy(U i) {
        if (i%2) Call(0x62b820,{0,P(brain)},{0});
        else brainlife32::ReleaseBrain(P(brain));
        Counts();
    }
};
} // namespace brainlife

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    using namespace brainlife;
    brainlife32::Register();
    HookJump(0xb7d2b0,reinterpret_cast<void*>(Log));
    for (U type:{0x18d71f8,0x18d7270}) {
        const char* expected=type==0x18d71f8 ? "SValuePair":"CAiPersonality";
        Check(!std::strcmp(reinterpret_cast<char*>(Call(Slot(type,3),{0,type})),expected));
        U copy[25]{};
        Call(0xb5cb00,{0,P(copy)});
        if (type==0x18d7270) {
            Call(0x675d90,{},{P(copy)});
            Check(copy[12]-copy[11]==20);
        }
        Call(Slot(type,2),{0,P(copy)},{0});
        Check(copy[0]==0x131f4a4 && !copy[11]);
    }
    auto code=Cases<Original>(argc,argv);
    Call(0x10a6690);Call(0x10a6600);
    Check(Word(0x18d7270)==0x131f4a4 && Word(0x18d71f8)==0x131f4a4);
    return code;
}
