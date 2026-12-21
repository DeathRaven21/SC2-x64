#include "entity_catch.h"
#include "weapon_script.h"
#include "../aiinputlua_fixture.h"

namespace inputlua {
using bvser32::Word;
struct Original {
    script32::State vm;
    U actor[0x34/4]{};
    void Execute(const char* script) { Check(!vm.Run(script)); }
    Original() {
        Execute(setup);
        Call(0x4fb060,{},{P(actor)});
        scripttask32::Attach(vm,P(actor),"actor");
    }
    ~Original() { Call(0x4fb400,{},{P(actor)}); }
    void Release(U index) {
        U refs[3][5]{};
        const char* names[]{"IsReady","GetShieldHealth","flag"};
        for (U i=0;i<3;++i) Call(0x4fb540,{0,P(actor),0,0,0,P(refs[i])},{P(names[i])});
        for (U i=0;i<3;++i) {
            U* ref=refs[(index+i)%3];
            U next=ref[3],prev=ref[4];
            U head=ref[0] ? Word(Word(ref[0]+0x1c))+0x134 : 0;
            Call(0x692160,{P(ref)});
            Check(!ref[0]);
            if (head) {
                Check(Word(prev ? prev+12 : head)==next);
                if (next) Check(Word(next+16)==prev);
            }
            Call(0x692160,{P(ref)});
        }
    }
    bool Ready() { return (Call(0x691c00,{},{P(actor),P("IsReady")})&255)!=0; }
    float Health() { return floats::FromBits(CallSSE(0x691e10,{},{P(actor)})); }
    void Clean() { Check(!vm.Top() && !actor[1]); }
    void CheckFailure() {
        // Invoke the real catch bodies separately. An exception from the
        // Microsoft CRT cannot unwind across this host's script state.
        entitycatch32::CheckHandler(0x1451c28,0x691df6,0x691dc0);
        entitycatch32::CheckHandler(0x1451bb8,0x692007,0x691fd1,-24);
    }
};
} // namespace inputlua

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    weaponvm::Prepare();
    int result=inputlua::Run<inputlua::Original>(argc>1 ? std::atoi(argv[1]) : 512);
    weaponvm::Finish();
    return result;
}
