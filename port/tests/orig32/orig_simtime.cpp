#include "script_state.h"
#include "../simtime_fixture.h"

namespace simtime {
struct Original {
    static float Multiplier(int speed) { return float(CallF(0x6129b0,{},{U(speed)})); }
    static int Speed(float value) { return int(Call(0x6129d0,{},{floats::Bits(value)})); }
    static void Lua() {
        script32::State vm;
        Call(0x1066540);
        auto* f=reinterpret_cast<U*>(Call(0x106b870));
        Check(P(f)==0x18d4718 && f[5]==0x613260 && !f[6]);
        Call(0x500e80,{0x1528284,0,0,0,0,P(vm.wrapper)});
        Check(!vm.Run(script) && !vm.Top());
        Check(Call(0x6132f0,{P(vm.wrapper)})==1 && vm.Top()==1);
        auto* top=*reinterpret_cast<U**>(vm.Get()+0x20);
        Check(top[-2]==3);
        Meta(reinterpret_cast<char*>(f[1]),reinterpret_cast<char*>(f[2]),reinterpret_cast<char*>(f[3]),
             floats::FromBits(top[-1]));
        Call(0x426690,{},{vm.Get(),1});
    }
};
} // namespace simtime

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return simtime::Run<simtime::Original>(argc,argv);
}
