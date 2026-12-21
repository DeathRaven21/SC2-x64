#include "ai_brain_lua.h"
#include "unit_runtime.h"
#include "../unitprefetch_fixture.h"

namespace unitprefetch {
using namespace aibrain32;
U issued;
extern "C" __attribute__((used)) U __cdecl MeshRequest(U out,const char* name,U type) {
    Check(type==1);
    Requested(name);
    Word(out)=++issued;Word(out+4)=0;
    return out;
}
static __attribute__((naked)) void Request() {
    asm volatile("pushl 8(%esp)\n\tpushl 8(%esp)\n\tpushl %esi\n\t"
                 "call _MeshRequest\n\taddl $12,%esp\n\tret");
}
struct Rules {
    U* vt;
    U methods[18]{},mesh[0x90/4]{},lods[6][14]{};
    static U __thiscall Find(Rules* self,stats32::Text* id) {
        Lookup(id->c_str());
        return std::strcmp(id->c_str(),"model")?0:P(self->mesh);
    }
    explicit Rules(const Case& c):vt(methods) {
        methods[17]=P(reinterpret_cast<void*>(Find));
        mesh[0x64/4]=P(lods);mesh[0x68/4]=P(lods+c.Count());
        for (U j=0;j<c.Count();++j) {
            auto s=c.Path(j);
            Check(s.size()<16);
            std::strcpy(reinterpret_cast<char*>(lods[j]+1),s.c_str());
            lods[j][5]=U(s.size());lods[j][6]=15;
        }
    }
};
struct Control {
    U vt,owners,observers,disposed=0,deleted=0;
    static void __thiscall Dispose(Control* p) { Check(!p->owners && !p->disposed);++p->disposed; }
    static void __thiscall Delete(Control* p) { Check(!p->observers && p->disposed);++p->deleted; }
};
struct Original {
    script32::State vm;
    unit32::Unit unit;
    Rules rules;
    U sim[0xb30/4]{},handles[128]{},previous=0,u=unit.Obj(),e=unit.Entity(),v=u+0x748;
    explicit Original(const Case& c):rules(c) {
        issued=0;
        previous=Call(0xecd710,{},{vm.Get()});
        Call(0xecd720,{},{vm.Get(),P(sim)});
        sim[0x8cc/4]=P(&rules);
        Apply(vm);
        U table[5]{};
        Call(0x500cb0,{0,0,0,0,P(vm.wrapper)},{0x1577d24,P(table)});
        blueprint32::Set(vm.Get(),table,"methods");
        blueprint32::Release(table);
        blueprint32::Run(vm,init);
        Call(0x4fb060,{},{e});unit32::SetupEntity(e,true);
        scripttask32::Attach(vm,e,"unit");
        Word(e+0x1a4)=P(sim);
        Word(v+4)=Word(v+8)=P(handles);Word(v+12)=P(handles)+sizeof(handles);
    }
    U Play(const Case& c) {
        blueprint32::Run(vm,c.Program());
        U n=(Word(v+8)-Word(v+4))/8;
        Check(n==issued);
        for (U i=0;i<n;++i) Check(handles[i*2]==i+1 && !handles[i*2+1]);
        if (c.seed&4) return U(n); // Also exercise ordinary unit teardown with requests pending.
        U methods[]{0,P(reinterpret_cast<void*>(Control::Dispose)),P(reinterpret_cast<void*>(Control::Delete))};
        U released=0;
        for (U i=0;i<n;++i) {
            bool retain=(c.seed+i)&1,observe=(c.seed+i)&2;
            Control state{P(methods),U(1+retain),U(1+observe)};
            handles[2*i+1]=P(&state);
            Call(0x7a16e0,{P(handles+2*i)});
            Check(state.owners==U(retain) && state.disposed==U(!retain));
            released+=state.disposed;
            if (retain) Call(0x7a16e0,{P(handles+2*i)});
            Check(state.disposed==1 && state.observers==U(observe) && state.deleted==U(!observe));
            handles[2*i+1]=0;
        }
        Call(0x7a16e0,{P(handles)});
        std::printf(" released=%u",released);
        return n;
    }
    ~Original() {
        Call(0x4fb400,{},{e});
        Call(0xecd720,{},{vm.Get(),previous});
    }
};
} // namespace unitprefetch
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    aibrain32::Setup();unit32::RegisterUnits(false);
    for (unsigned f:{0x5046e0,0x1066630,0x106f210,0x107c0b0,0xb661b0}) Call(f);
    bvser32::Word(0x18f8668)=1;
    HookJump(0x4d8710,reinterpret_cast<void*>(unitprefetch::Request));
    return unitprefetch::Cases<unitprefetch::Original>(argc,argv);
}
