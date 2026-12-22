#include "script_state.h"
#include "bvser.h"
#include "../mauilazy_fixture.h"

namespace mauilazy {
struct Original {
    script32::State vm;
    U value[5]{};
    Original() { Check(Get()==0); }
    ~Original() { Release(); }
    void Release() { if (*value) Call(0x422870,{0,P(value)}); }
    void Run(const char* s) { Check(!vm.Top() && !vm.Run(s)); }
    void Create() {
        Release();
        Check(Call(0x980160,{0,0,0,0,P(vm.wrapper)},{P(value)})==P(value));
        Check(*value && !vm.Top());
    }
    float Get() { return float(CallF(0x980340,{},{P(value)})); }
    void Set(float x) { Call(0x9804e0,{},{P(value),Bits(x)}); }
    std::string Trace() {
        Call(0x46f8c0,{},{vm.Get(),P("trace")});
        std::string text=reinterpret_cast<const char*>(Call(0x41b060,{},{vm.Get(),U(-1)}));
        Call(0x426690,{},{vm.Get(),1});
        return text;
    }
};
} // namespace mauilazy

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    bvser32::Redirect();
    return mauilazy::Cases<mauilazy::Original>(argc,argv);
}
