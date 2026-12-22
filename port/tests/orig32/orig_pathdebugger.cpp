#include "script_task.h"
#include "../pathdebugger_fixture.h"

namespace pathdebugger {
using bvser32::Word;
using bvser32::Slot;
struct Original {
    script32::State vm;
    Original() {
        Call(Slot(0x18cde58,0),{0,0x18cde58},{P(vm.wrapper)});
        Call(0x500e80,{0x1528294,0,0,0,0,P(vm.wrapper)});
        Check(Top()<=1);
        if (Top()) Call(0x426690,{},{vm.Get(),1});
    }
    int Top() const { return vm.Top(); }
    U Count() const { return taskcounts32::Count(0x4fbff0); }
    void Exec(const char* s) { Check(vm.Run(s)==0); }
    void WrongType() {
        U base[0x34/4]{};
        Call(0x4fb060,{},{P(base)});
        scripttask32::Attach(vm,P(base),"wrong");
        Exec("badtype()");
        Call(0x4fb400,{},{P(base)});
    }
    void Probe() {
        Call(0x46f8c0,{},{vm.Get(),P("first")});
        U value[5]{};
        Call(0x46f450,{0,P(value)},{P(vm.wrapper),U(-1)});
        Call(0x426690,{},{vm.Get(),1});
        U p=Call(0x9ce070,{0,0,0,0,0,P(value)},{P(vm.wrapper)});
        Check(p && Word(p)==0x1394434);
        U type=Call(Slot(p,0),{0,p}),ref[2]{};
        Call(Slot(p,1),{0,p},{P(ref)});
        Check(type==0x18ed350 && ref[0]==p && ref[1]==type && Word(type+8)==0x34);
        std::printf("%s",reinterpret_cast<const char*>(Call(0x9cda00,{0,type})));
        Call(0x41f710,{0,P(value)});
    }
};
} // namespace pathdebugger
int main(int argc,char** argv) {
    using namespace pathdebugger;
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    SetImport(0x10c53b0,reinterpret_cast<void*>(RtlUnwind));
    taskcounts32::Prepare();
    bvser32::Redirect();
    for (U f:{0xb5ec70,0xb5edb0,0x1066240,0x10662a0,0x10662b0,0x1066560,
              0x1088360,0x1088380,0x10883a0,0x10883b0,0x1088400}) Call(f);
    for (U f=Word(0x1528298);f;f=Word(f+16))
        Describe(reinterpret_cast<const char*>(Word(f+4)),
                 reinterpret_cast<const char*>(Word(f+8)),reinterpret_cast<const char*>(Word(f+12)));
    int result=Run<Original>(argc>1?std::atoi(argv[1]):256);
    for (U f:{0x10ba6f0,0x109bca0,0x109bc40,0x109bbb0}) Call(f);
    return result;
}
