#include "navigator_reflect.h"
#include "navcontrol.h"
#include "../navlua_fixture.h"

namespace navlua {
using bvser32::Slot;
// A Lua error uses a nonlocal exit. Hold the temporary outside the protected
// x86 call so a missing exception runtime cannot strand a LuaPlus reference.
static U wrapper,argument[5]{};
static int __cdecl Probe(U) {
    Call(0x46f450,{0,P(argument)},{wrapper,1});
    Call(0x664fd0,{0,0,0,0,0,P(argument)},{wrapper});
    return 0;
}
struct Driver : Original {
    script32::State vm;
    static void Init() {
        navigator32::Register();
        nav32::Redirect();spatial32::Prepare();
        HookJump(0xf05a6b,reinterpret_cast<void*>(&_stricmp));
        SetImport(0x10c5588,reinterpret_cast<void*>(GetCurrentThreadId));
        for (U f:{0x10671e0,0x106c0c0,0x106c0a0,0x106e430,0x1066630,0x106dfa0}) Call(f);
        for (U f=0x106e300;f<0x106e3c0;f+=16) Call(f);
        Call(0x107fdf0);
        for (U f=Word(0x152933c);f;f=Word(f+16))
            std::printf("%s [%s] [%s]\n",reinterpret_cast<const char*>(Word(f+4)),
                reinterpret_cast<const char*>(Word(f+8)),reinterpret_cast<const char*>(Word(f+12)));
    }
    static void Finish() {
        Check(!taskcounts32::Count(0x4fbff0));
        navigator32::Finish();
    }
    void Run(const std::string& script) { blueprint32::Run(vm,script); }
    Driver(OriginalEngine& e,const Frame& d):Original(e,d) {
        Word(u+0x358)=8;Word(u+0x35c)=5;Set(0xc2,0);
        U binding=Word(0x1528288);
        Call(Slot(binding,0),{0,binding},{P(vm.wrapper)});
        for (U i=0;i<=U(d.index%2);++i) Call(0x500e80,{0x1529338,0,0,0,0,P(vm.wrapper)});
        Check(vm.Top()<=1);
        if (vm.Top()) Call(0x426690,{},{vm.Get(),1});
        Run(program);
        Call(0x664000,{n+0x64,0});
        Call(0x4fb060,{},{n+0x24});
        Word(n+0x24)=d.air?0x1365a58:0x13659c0;
        Call(0x4fb060,{},{tgt});
        Word(tgt)=0x1371a24;
        scripttask32::Attach(vm,n+0x24,"current");
        scripttask32::Attach(vm,tgt,"target");
    }
    void Close() {
        Call(0x664000,{n+0x64,0});
        Call(0x4fb400,{},{n+0x24});
        wrapper=P(vm.wrapper);
        U callback[7]{0x133b3ac,P("probe"),P(""),P(""),0,P(reinterpret_cast<void*>(Probe)),0};
        Call(0x501450,{0,P(callback)},{wrapper});
        for (const char* text:{"bad(probe,{})","bad(probe,target)","bad(probe,current)"}) {
            Run(text);
            blueprint32::Release(argument);
        }
        Call(0x4fb400,{},{tgt});
        std::printf("[%s]",blueprint32::Result(vm).c_str());
    }
};
} // namespace navlua
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return navlua::Cases<navcontrol::OriginalEngine,navlua::Driver>(argc,argv);
}
