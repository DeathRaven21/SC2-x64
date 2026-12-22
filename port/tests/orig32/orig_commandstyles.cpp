#include "script_state.h"
#include "unit_command.h"
#include "../commandstyles_fixture.h"

namespace commandstyles {
using bvser32::Word;
static U services[16],resources[11],*resource=resources,owner[14];
struct Ref { U token,control; };
struct Control { U table,strong,weak,token; };
static Control controls[128];
static U table[3];
static void __thiscall Dispose(Control* c) { Check(!c->strong && c->weak==1); }
static void __thiscall Destroy(Control* c) { Check(!c->strong && !c->weak); }
static Ref* Assign(Ref* out,U id) {
    if (id) controls[id]={P(table),1,1,id};
    *out={id,id?P(controls+id):0};
    return out;
}
static U __thiscall Resources(U) { return P(&resource); }
static Ref* __thiscall Line(U,Ref* out,const char* name,U watcher,U flag) {
    Check(!watcher);
    return Assign(out,Load(name,false,flag&255));
}
static Ref* __cdecl Icon(Ref* out,const char* name,U border) {
    return Assign(out,Load(name,true,border));
}
static void Install() {
    Word(0x18ca5d0)=P(owner);
    Word(0x1937314)=1;
    Word(0x18f9760)=P(services);
    services[14]=P(reinterpret_cast<void*>(Resources));
    resources[10]=P(reinterpret_cast<void*>(Line));
    table[1]=P(reinterpret_cast<void*>(Dispose));
    table[2]=P(reinterpret_cast<void*>(Destroy));
    HookJump(0x44e090,reinterpret_cast<void*>(Icon));
}
struct Original {
    script32::State state;
    U graph[0xfe4/4]{};
    Original() {
        owner[12]=P(state.wrapper);
        for (U i=0;i<46;++i) {
            U s=P(graph)+4+i*0x54;
            Check(Call(0xa23940,{0,s})==s);
        }
    }
    ~Original() {
        for (U i=46;i;--i) Call(0xa23f50,{0,P(graph)+4+(i-1)*0x54});
        for (auto& c:controls) Check(!c.strong && !c.weak);
        owner[12]=0;
    }
    void Read(const std::string& script) {
        Check(!state.Run(script.c_str()));
        int top=state.Top();
        Call(0xa242e0,{},{P(graph)});
        Check(state.Top()==top);
        for (U i=0;i<46;++i) {
            auto* s=graph+1+i*21;
            Record(s[0],s[17],s[19],s+2);
        }
    }
};
} // namespace commandstyles
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    bvser32::Redirect();
    cmd32::RegisterCommand();
    Call(0xb661b0);
    Call(0x1065f10);
    commandstyles::Install();
    int result=commandstyles::Run<commandstyles::Original>(argc,argv);
    cmd32::ReleaseCommand();
    return result;
}
