#include "script_task.h"
#include "unit_runtime.h"
#include "../motorlua_fixture.h"

namespace motorlua {
using namespace bvser32;
// Keep the argument outside the LuaPlus frame so it can be released
// after the protected call exits through the VM error path.
static U argument[5]{},wrapper;
static int __cdecl Probe(U) {
    Call(0x46f450,{0,P(argument)},{wrapper,1});
    Call(0x7843d0,{0,0,0,0,0,P(argument)},{wrapper});
    return 0;
}

struct Original {
    script32::State vm;
    unit32::Entity actor;
    U e=actor.Obj();

    static void Setup() {
        scripttask32::Setup();
        unit32::RegisterUnits(false,false,true);
        for (U f:{0x107fdd0,0x106f500,0x10783e0,0x107fdf0,0x1078bc0,0x1078be0,
                  0x1078e20,0x1078e40,0x1078e80,0x1078f30,0x1078f50,0x1078f90,
                  0x7844d0,0x7857f0,0x1078ec0,0x1078ed0,0x1078ef0,0x1078f00,
                  0x1078f20,0x1078fd0,0x1078fe0,0x1079000,0xb661b0}) Call(f);
        for (U f=Word(0x152933c);f;f=Word(f+16))
            std::printf("%s [%s] [%s]\n",reinterpret_cast<const char*>(Word(f+4)),
                reinterpret_cast<const char*>(Word(f+8)),reinterpret_cast<const char*>(Word(f+12)));
    }
    static void Finish() {
        Check(!taskcounts32::Count(0x784190) && !taskcounts32::Count(0x7853b0));
        for (U f:{0x10ad570,0x10ad540,0x10ad510,0x10ad4b0,0x10ad490,
                  0x10ad460,0x10ad430,0x10ad3d0,0x10ad1e0,0x10ad180}) Call(f);
        scripttask32::Finish();
    }
    void Run(const std::string& s) {
        Check(!vm.Run(s.c_str()) && !vm.Top());
    }
    Original() {
        Call(0x4fb060,{},{e});
        unit32::SetupEntity(e);
        Call(0x500e80,{0x1529338,0,0,0,0,P(vm.wrapper)});
        if (vm.Top()) Call(0x426690,{},{vm.Get(),U(vm.Top())});
        wrapper=P(vm.wrapper);
        U fn[7]{0x133b3ac,P("probe"),P(""),P(""),0,P(reinterpret_cast<void*>(Probe)),0};
        Call(0x501450,{0,P(fn)},{wrapper});
        Run(init);
        scripttask32::Attach(vm,e,"entity");
    }
    ~Original() {
        Call(0x784150,{e+0x2a8});
        Call(0x4fb400,{},{e});
    }
    void Expired() {
        for (auto text:{"assert(not pcall(probe,{}))","assert(not pcall(probe,first))",
                       "assert(not pcall(probe,second))"}) {
            Run(text);
            Call(0x41f710,{0,P(argument)});
        }
    }
    void Owner(U m,bool fall) {
        U owner=0,base=0;
        Call(fall?0x784100:0x785370,{P(&owner),m});
        Check(Call(fall?0x784260:0x785480,{P(&owner)})==m);
        Call(0x784140,{P(&base),Call(fall?0x784130:0x7853a0,{0,P(&owner)})});
        Check(base==m && !owner);
        Call(fall?0x784110:0x785380,{P(&owner)});
    }
    void Fall() {
        U m=Word(e+0x2a8);
        Check(m && Word(m)==0x13740b4);
        Check(taskcounts32::Count(0x784190)==1 && !taskcounts32::Count(0x7853b0));
        Owner(m,true);
        auto* data=reinterpret_cast<float*>(m+0x38);
        Trace(data[0],data[1],data[2],bool(Word(m+0x44)&255));
    }
    void Sink() {
        U m=Word(e+0x2a8);
        Check(m && Word(m)==0x1374188);
        Check(!taskcounts32::Count(0x784190) && taskcounts32::Count(0x7853b0)==1);
        Owner(m,false);
        Trace(0,0,*reinterpret_cast<float*>(m+0x38),false);
    }
};
} // namespace motorlua

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return motorlua::Cases<motorlua::Original>(argc,argv);
}
