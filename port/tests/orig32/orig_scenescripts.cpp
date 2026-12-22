#include "script_state.h"
#include "statvalues.h"
#include "bvser.h"
#include "../scenescripts_fixture.h"

namespace scenescripts {
using bvser32::Word;
constexpr U strings=0x18f24d8,colors=0x18f24ec;
script32::State* state;
template<class T> U Address(T f) { return P(reinterpret_cast<void*>(f)); }
U __cdecl Current() { return P(state->wrapper); }
void __cdecl Resources() {}
bool __thiscall Info(U,const char* path,U info) {
    Check(!info);
    return Exists(path);
}
bool __cdecl Execute(const char* path,U env) {
    int file=File(path);
    if (!Loaded(file)) return false;
    U L=state->Get();
    Call(0x46f8c0,{},{L,P("fill")});
    Call(0x4267e0,{0,env});
    Call(0x46f8c0,{},{L,P(file?"one":"zero")});
    Check(!Call(0xececf0,{},{L,2,0,0}));
    return true;
}

struct Original {
    script32::State vm;
    U files[6]{},vfs=P(files),manager[23]{};
    Original() {
        state=&vm;
        files[5]=Address(Info);
        manager[22]=P(&vfs);
        Word(0x18ca488)=P(manager);
        Call(0x46f3c0,{0,strings},{P(vm.wrapper)});
        Call(0x46f3c0,{0,colors},{P(vm.wrapper)});
        Eval("zero=0 one=1");
        Eval(setup);
    }
    ~Original() {
        Call(0x41f710,{0,strings});
        Call(0x41f710,{0,colors});
        Word(0x18ca488)=0;
        state=nullptr;
    }
    void Initialize() { Call(0xb26290);Check(!vm.Top()); }
    void Eval(const std::string& code) { Check(!vm.Run(code.c_str()) && !vm.Top()); }
    std::string Text(const char* key,const char* group) {
        stats32::Text result{};
        Check(Call(0xb27a70,{0,P(group),0,0,0,P(key)},{P(&result)})==P(&result));
        Check(!vm.Top());
        return stats32::Take(result);
    }
    U Color(const char* key) {
        U value=Call(0xb27c40,{0,P(key)});
        Check(!vm.Top());
        return value;
    }
    std::string Result() {
        auto L=vm.Get();
        Call(0x46f8c0,{},{L,P("result")});
        std::string value=reinterpret_cast<const char*>(Call(0x41b060,{},{L,U(-1)}));
        Call(0x426690,{},{L,1});
        return value;
    }
};
} // namespace scenescripts
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    using namespace scenescripts;
    script32::Runtime runtime;
    stats32::PrepareValues(true);
    Call(0x1065f10);
    HookJump(0xac1100,reinterpret_cast<void*>(Current));
    HookJump(0x47b920,reinterpret_cast<void*>(Resources));
    HookJump(0x503090,reinterpret_cast<void*>(Execute));
    HookJump(0xb284f0,reinterpret_cast<void*>(Fonts));
    HookJump(0xb0ebf0,reinterpret_cast<void*>(Actions));
    int result=Run<Original>(argc,argv);
    Call(0x109b920);
    return result;
}