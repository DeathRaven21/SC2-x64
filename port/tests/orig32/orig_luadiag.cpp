#include "script_state.h"
#include "bvser.h"
#include "../luadiag_fixture.h"

namespace diag {
using namespace bvser32;
struct Text {
    U raw[7]{};
    std::string Bytes() const {
        const auto* p=raw[6]<16 ? reinterpret_cast<const char*>(raw+1) : reinterpret_cast<const char*>(raw[1]);
        return {p,raw[5]};
    }
    ~Text() { Call(0x4034a0,{0,P(raw)}); }
};
static void __cdecl Log(const char* text) { std::printf("log %s\n",text); }
static void __cdecl Raise(U L) {
    std::printf("err %s\n",reinterpret_cast<char*>(Call(0x41b060,{},{L,U(-1)})));
    Call(0x426690,{},{L,1});
}
struct Original {
    script32::State vm;
    U L=vm.Get();
    U raw[30]{},vt[6]{},pairs[8]{},ref[2]{P(&value),P(raw)};
    static inline Original* current;
    static int __cdecl Test(U L) {
        Check(current->L==L);
        current->Trace();
        Call(0x5094e0,{0,P(current->ref)},{P(current->vm.wrapper),P(choice)});
        Check(!current->vm.Top());
        return 0;
    }
    Original() {
        current=this;
        raw[0]=P(vt);
        vt[5]=0xb5ceb0;
        raw[25]=P("F_");
        raw[27]=P(pairs);
        raw[28]=raw[29]=P(pairs+8);
        for (int i=0;i<4;++i) {
            pairs[2*i]=1<<i;
            pairs[2*i+1]=P(names[i]);
        }
        HookJump(0xb7d2b0,reinterpret_cast<void*>(Log));
        HookJump(0xecfed0,reinterpret_cast<void*>(Raise));
        auto form=Call(0x1066890);
        Word(form+4)=P("test");
        Word(form+20)=P(reinterpret_cast<void*>(Test));
        Call(Slot(form,0),{0,form},{P(vm.wrapper)});
    }
    void Trace() {
        int top=vm.Top();
        Text trace;
        Check(Call(0x50a2e0,{0,0,0,0,P(&trace),P(vm.wrapper)})==P(&trace));
        std::printf("trace %s\n",trace.Bytes().c_str());
        Call(0x50a340,{0,0,0,0,0,P(vm.wrapper)});
        Check(vm.Top()==top);
    }
    std::string Quote(const char* text) {
        Text result;
        Check(Call(0x509380,{},{P(&result),P(text)})==P(&result));
        return result.Bytes();
    }
    void Run(const char* script,const char* name) {
        Check(!vm.Run(script,name) && !vm.Top());
    }
};
} // namespace diag
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    bvser32::Redirect();
    return diag::Run<diag::Original>(argc>1 ? std::atoi(argv[1]) : 512);
}
