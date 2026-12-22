#include "console.h"
#include "blueprint.h"
#include "../scenariocon_fixture.h"

namespace scenariocon {
using bvser32::Word;
struct Original {
    alignas(8) U data[0xb70/4]{},sim=P(data);
    script32::State vm;
    Original() {
        Call(0xb7f3f0,{sim+0x58});
        Word(sim+0x8dc)=P(vm.wrapper);
        for (U fn:{0x107fe80,0x107ff00}) Call(fn);
        console32::TempText name("ScenarioMethod"),crash("sim_DebugCrash");
        U first=Call(0x861f70,{},{P(&name)}),second=Call(0x861f70,{},{P(&crash)});
        Check(first==0x18e4e7c && Word(first+12)==0x87ecf0 && (Word(first+8)&255));
        Check(second==0x18e4ed8 && Word(second+12)==0x87efc0 && !(Word(second+8)&255));
        blueprint32::Run(vm,init);
    }
    ~Original() {
        Call(0x10b1e30);
        Call(0x10b1dc0);
        for (U offset:{0x90c,0x9fc,0xaac}) {
            if (Word(sim+offset)) Call(0xbbc8a0,{},{Word(sim+offset)});
        }
    }
    void Run(const char* command,bool cheats,U sender) {
        Word(sim+0x954)=sender;
        *reinterpret_cast<unsigned char*>(sim+0x906)=cheats;
        // Exercise the disabled gate only. A permitted debug stop is
        // tested solely on the native path through a diagnostic sink.
        if (!cheats) Call(0x87efc0,{},{sim});
        Call(0x861fa0,{},{sim,P(command),0,0,0});
        std::printf("%s %d ",blueprint32::Result(vm).c_str(),vm.Top());
        for (U p=Word(sim+0x90c);p<Word(sim+0x910);p+=4) std::printf("%u,",Word(p));
        U digest[4]{};
        Call(0xb7fcd0,{0,0,0,0,sim+0x58,P(digest)});
        floats::Print(digest);
        std::puts("");
        blueprint32::Run(vm,"result=''");
    }
};
} // namespace scenariocon

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    console32::PrepareOutput();
    Call(0x417a30);
    Call(0x420030);
    int status=scenariocon::Cases<scenariocon::Original>(argc,argv);
    console32::FinishCommands();
    return status;
}
