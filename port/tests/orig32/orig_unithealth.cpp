#include "script_task.h"
#include "unit_runtime.h"
#include "../unithealth_fixture.h"
#include <cstring>

namespace unithealth {
using bvser32::Word;
static U __thiscall Value(U p) { return p+4; }
static U errors=0;
static void __cdecl CallbackError(U state) {
    Check(state!=0);
    ++errors;
}
static void CheckHandler() {
    // The runner cannot unwind MSVC exceptions into the test CRT. Verify
    // the runtime_error catch entry and resume point, then observe actual
    // Lua errors while 0x767920 restores the original stack itself.
    U info=Word(Word(0x766706)+1),block=Word(info+16),entry=Word(block+16);
    Check(Word(info+12)==1 && Word(block+12)==1 && Word(entry)==8);
    Check(!std::strcmp(reinterpret_cast<const char*>(Word(entry+4)+8),".?AVruntime_error@std@@"));
    Check(Word(entry+8)==U(-20) && Word(entry+12)==0x766914);
    Check(Word(0x76691f)==0x7668dc);
    HookJump(0xed0e50,reinterpret_cast<void*>(CallbackError));
}
struct Original {
    script32::State vm;
    unit32::Unit unit;
    unit32::Entity other;
    U sim[0xb20/4]{},s=P(sim),u=unit.Obj(),e=unit.Entity(),head=s+0xae8;
    U vt[3]{0,0,P(reinterpret_cast<void*>(Value))},var[2]{P(vt)},values[1]{P(var)};
    Original() {
        Call(0x4fb060,{},{e});unit32::SetupEntity(e,true);
        Check(!vm.Run(script));scripttask32::Attach(vm,e,"actor");
        Word(u+0x1ac)=s;Word(s+0x9fc)=P(values);Word(s+0xa00)=P(values)+4;
        Word(0x18dd01c+12)=0;
    }
    static void Reset(U p) { Word(p)=Word(p+4)=p; }
    void Add(U p) {
        Word(p)=Word(head);Word(p+4)=head;Word(Word(head)+4)=p;Word(head)=p;
    }
    void Pad() { Call(0x46f8c0,{},{vm.Get(),P("actor")}); }
    void Unpad() {
        Check(vm.Top()==1 && errors==2);
        Call(0x426690,{},{vm.Get(),1});
    }
    void Begin(float hp,float cap,U i) {
        var[1]=i&1;Word(e+0x8c)=Bits(hp);Word(e+0x90)=Bits(cap);
        Word(u+0x18c)=U((i&2)!=0)<<8;Word(u+0x300)=i%5==1;
        Reset(head);Reset(e+0x60);Reset(other.Obj()+0x60);
        if (i%3) Add(e+0x60);
        Add(other.Obj()+0x60);
    }
    void Apply(int op,float value) {
        if (op==0) Call(0x75fe00,{e},{Bits(value)});
        else {
            if (op==1) Word(u+0x300)=0;
            Call(0x79e3c0,{0,e},{other.Obj(),Bits(value)});
        }
        std::printf(" %x:%d%d",Word(e+0x8c),Word(e+0x60)!=e+0x60,Word(head)==e+0x60);
    }
    void End() {
        Check(!vm.Top());
        Call(0x46f8c0,{},{vm.Get(),P("result")});
        std::printf(" %s\n",reinterpret_cast<const char*>(Call(0x41b060,{},{vm.Get(),U(-1)})));
        Call(0x426690,{},{vm.Get(),1});Check(!vm.Run("result=''"));
    }
    ~Original() { Call(0x4fb400,{},{e}); }
};
} // namespace unithealth
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    scripttask32::Setup();
    unithealth::CheckHandler();
    int result=unithealth::Cases<unithealth::Original>(argc,argv);
    scripttask32::Finish();
    return result;
}
