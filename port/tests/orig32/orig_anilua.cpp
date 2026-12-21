#include "anipose.h"
#include "script_task.h"
#include "unit_runtime.h"
#include "blueprint_types.h"
#include "../anilua_fixture.h"

namespace anilua {
using namespace bvser32;
struct Resource : scm32::Resource {
    Resource() { Check(Load("controller.scm")); }
    ~Resource() { Drop(); }
};
// Calling a failing Lua binding directly would unwind a LuaPlus argument
// temporary through the offline loader. Keep it live across the protected
// call and invoke the same original receiver checks used by the bindings.
static U argument[5]{},wrapper,requireFn;
static int __cdecl Require(U) {
    Call(0x46f450,{0,P(argument)},{wrapper,1});
    Call(requireFn,{0,0,0,0,0,P(argument)},{wrapper});
    return 0;
}
struct Original {
    script32::State vm;
    Resource mesh;
    pose32::Pose pose{mesh,1},aim{pose};
    unit32::Unit unit;
    U sim[0xb70/4]{},actor[6]{pose.p,0,aim.p,0,P(actor)+16,P(actor)+16};
    static void Pair(U f) { Call(f);Call(f+0x20); }
    static void Setup() {
        SetImport(0x10c5588,reinterpret_cast<void*>(GetCurrentThreadId));
        scripttask32::Setup();
        scm32::Prepare();
        unit32::RegisterUnits(false,false,true);
        Call(0x1074fc0);
        for (U f:{0x1098040,0x1098090,0x1098220,0x10756e0,0x1075050,0x638f70,0x638f90,0xb661b0})
            Call(f);
        for (U f:{0x106c500,0x106d8c0,0x106fef0,0x1070460,0x1070a60,0x1071440,0x1071fe0,
                  0x10722f0,0x10728f0,0x1073ad0,0x1073e50,0x1075010}) Pair(f);
        for (U f:{0x10750b0,0x10750c0,0x10750d0,0x10750e0,0x10756c0,
                  0x1075740,0x1075750,0x1075760,0x1075770}) Call(f);
        for (U f:{0x1079a40,0x107adf0,0x107cdd0,0x107d870,0x107e760,0x107fa90,0x1081790}) Pair(f);
        Call(0x107fdf0);
        for (U f:{0x1070280,0x107b270,0x107b280,0x107b290}) Call(f);
        for (U f=Word(0x152933c);f;f=Word(f+16))
            std::printf("%s [%s] [%s]\n",reinterpret_cast<const char*>(Word(f+4)),
                reinterpret_cast<const char*>(Word(f+8)),reinterpret_cast<const char*>(Word(f+12)));
    }
    static void Done() {
        Check(!Word(0x18dab28));
        Call(0x10aa220);
        Call(0x10aa240);
        Call(0x10aa600);
        scripttask32::Finish();
    }
    void Run(const char* text) { blueprint32::Run(vm,text); }
    void Start(bool twice) {
        U obj=unit.Obj();
        Call(0x795830,{obj});
        Word(obj)=0x13759e4;
        Call(0x4fb060,{},{unit.Entity()});
        unit32::SetupEntity(unit.Entity(),true);
        Word(P(sim)+0x8dc)=P(vm.wrapper);
        Word(obj+0x1ac)=P(sim);
        Word(obj+0x82c)=P(actor);
        U binding=Word(0x1528288);
        Call(Slot(binding,0),{0,binding},{P(vm.wrapper)});
        for (int i=0;i<=int(twice);++i) Call(0x500e80,{0x1529338,0,0,0,0,P(vm.wrapper)});
        Check(vm.Top()<=1);
        if (vm.Top()) Call(0x426690,{},{vm.Get(),1});
        U table[5]{};
        Call(0x500cb0,{0,0,0,0,P(vm.wrapper)},{0x1577d24,P(table)});
        blueprint32::Set(vm.Get(),table,"U");
        blueprint32::Release(table);
        Run("unit={}");
        scripttask32::Attach(vm,unit.Entity(),"unit");
        Run(setup);
        Show(Call(0x712a10,{0,P(actor),P("joint_2")}));
        Show(Call(0x712a10,{0,P(actor),P("missing")}));
        Call(0x46f8c0,{},{vm.Get(),P("sample")});
        U arg[2]{P(vm.wrapper),1};
        Show(Call(0x712ae0,{P(actor)},{P(arg)}));
        Call(0x426690,{},{vm.Get(),1});
    }
    void Trace() {
        U count=0;
        for (U p=actor[5];p!=P(actor)+16;p=Word(p+4)) {
            U m=p-0x44;
            Check(++count<=3 && Word(m+0x70)==P(actor) && Word(m+0x74)==P(sim));
            Show(Word(m+0x4c));Show(Word(m+0x78)&255);
            for (U b=Word(m+0x50);b!=Word(m+0x54);b+=8) Show(Word(b+4)&65535);
            Show(Word(Word(m+0x50)));Show(Word(Word(m+0x50)+8));Show(Word(m+0x90));
            Print(Word(m+0x88));Print(Word(m+0x8c));
            for (U i=0;i<6;++i) Print(Word(m+0x98+i*4));
        }
        Check(count==3);
    }
    void Finish(bool errors) {
        Check(actor[4]==P(actor)+16 && actor[5]==actor[4] && !Word(unit.Obj()+4));
        if (errors) {
            wrapper=P(vm.wrapper);
            U callback[7]{0x133b3ac,P("probe"),P(""),P(""),0,P(reinterpret_cast<void*>(Require)),0};
            Call(0x501450,{0,P(callback)},{wrapper});
            Run(checkErrors);
            U checks[]{0x70e580,0x70e580,0x714b20,0x714a20,0x70e580,0x64e5a0};
            for (U i=0;i<6;++i) {
                requireFn=checks[i];
                std::string source=failures[i];
                source.replace(4,source.find(',')-4,"probe");
                Run(source.c_str());
                blueprint32::Release(argument);
            }
        }
        std::printf(" %s",blueprint32::Result(vm).c_str());
        Call(0x4fb400,{},{unit.Entity()});
    }
};
} // namespace anilua
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return anilua::Cases<anilua::Original>(argc,argv);
}
