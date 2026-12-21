#include "aim_runtime.h"
#include "../aimlua_fixture.h"

namespace aimtest {
// Keep the LuaPlus argument live outside the protected call so failures
// do not require an x86 C++ exception unwinder in the offline runner.
static U argument[5]{},wrapper,requireFn;
static int __cdecl Require(U) {
    Call(0x46f450,{0,P(argument)},{wrapper,1});
    Call(requireFn,{0,0,0,0,0,P(argument)},{wrapper});
    return 0;
}

struct Original : OriginalRuntime {
    using OriginalRuntime::OriginalRuntime;
    static void Setup() {
        SetImport(0x10c5588,reinterpret_cast<void*>(GetCurrentThreadId));
        RegisterTypes();
        for (U f:{0x1074c90,0x1074cb0,0x1074df0,0x1074e00,0x1074e10,0x1074e20,0x1074e30,
                  0x1074e40,0x1074e50,0x1074e60,0x1074e70,0x1074e80,0x107fdf0}) Call(f);
        for (U f=Word(0x152933c);f;f=Word(f+16))
            std::printf("%s [%s] [%s]\n",reinterpret_cast<const char*>(Word(f+4)),
                reinterpret_cast<const char*>(Word(f+8)),reinterpret_cast<const char*>(Word(f+12)));
        for (U f:{0x10756c0,0x1075740,0x1075750,0x1075760,0x1075770}) Call(f);
    }
    static void Done() {
        for (U f:{0x10aa0e0,0x10aa240,0x10aa600}) Call(f);
        scripttask32::Finish();
    }
    void Run(const char* text) { blueprint32::Run(vm,text); }
    void Bind(bool twice) {
        for (int i=0;i<=int(twice);++i) Call(0x500e80,{0x1529338,0,0,0,0,P(vm.wrapper)});
        Check(vm.Top()<=1);
        if (vm.Top()) Call(0x426690,{},{vm.Get(),1});
        U prototype[5]{};
        Check(Call(0x70a330,{0,0,0,0,P(vm.wrapper),P(prototype)})==P(prototype));
        Check(prototype[0]==P(vm.wrapper));
        Call(0x41f710,{0,P(prototype)});
    }
    void Trace() {
        Show(Word(w+0x98));
        U count=0;
        for (U p=actor[5];p!=P(actor)+16;p=Word(p+4)) {
            U a=p-0x44;
            Check(++count<=5 && Word(a+0x88)==w+0x14);
            std::printf("[%s]",reinterpret_cast<const char*>(Word(a+0xa8)<16 ? a+0x94:Word(a+0x94)));
            Show(Word(a+0x4c));Show(Byte(a+0xb4));Show(Byte(a+0xb5));Show(Byte(a+0xe0));
            Show(Word(Word(a+0x50)));Show(Word(Word(a+0x50)+8));Show(Word(a+0xc0));
            Show(Word(a+0xe4));Show(Word(a+0xe8));
            Print(Word(a+0xb8));Print(Word(a+0xbc));Print(Word(a+0x10c));
            for (U i=0;i<6;++i) Print(Word(a+0xc8+4*i));
            Byte(a+0xe0)=1;
        }
        Check(count==5);
    }
    void Finish(bool errors) {
        Check(actor[4]==P(actor)+16 && actor[4]==actor[5] && !Word(w+0x14));
        if (errors) {
            wrapper=P(vm.wrapper);
            U callback[7]{0x133b3ac,P("probe"),P(""),P(""),0,P(reinterpret_cast<void*>(Require)),0};
            Call(0x501450,{0,P(callback)},{wrapper});
            for (auto* text:failures) {
                std::string source=text;
                requireFn=source[4]=='C' ? 0x70a610:0x70a710;
                source.replace(4,source.find(',')-4,"probe");
                Run(source.c_str());
                blueprint32::Release(argument);
            }
        }
        std::printf(" %s",blueprint32::Result(vm).c_str());
    }
};
} // namespace aimtest
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return aimtest::LuaCases<aimtest::Original>(argc>1?std::atoi(argv[1]):256);
}
