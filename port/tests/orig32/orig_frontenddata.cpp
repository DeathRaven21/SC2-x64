#include "blueprint.h"
#include "../frontenddata_fixture.h"

namespace frontenddata {
using bvser32::Word;
static int __cdecl Print(const char* format,const char* message) {
    Check(!std::strcmp(format,"%s\n"));
    return std::printf(format,message);
}
static void __cdecl Raise(U L) {
    std::printf("err:%s\n",reinterpret_cast<const char*>(Call(0x41b060,{},{L,U(-1)})));
    Call(0x426690,{},{L,1});
}
struct Original {
    script32::State owner,second;
    Original() {
        HookJump(0xf02aef,reinterpret_cast<void*>(Print));
        HookJump(0xecfed0,reinterpret_cast<void*>(Raise));
        Word(0x18ca654)=P(owner.wrapper);
        for (U f:{0x1066560,0x108b450,0x108b460}) Call(f);
        for (U p=Word(0x1528298);p;p=Word(p+16))
            std::printf("%s %s %s\n",reinterpret_cast<char*>(Word(p+4)),reinterpret_cast<char*>(Word(p+8)),
                                     reinterpret_cast<char*>(Word(p+12)));
        for (auto* state:{&owner,&second}) Call(0x500e80,{0x1528294,0,0,0,0,P(state->wrapper)});
    }
    ~Original() { Word(0x18ca654)=0; }
    void Errors() {
        blueprint32::Run(owner,trace);
        // The stock error path needs its own VM unwinder. Call the two
        // original diagnostics with the exact strings from the branches.
        for (U msg:{0x131ea58,0x131ed28}) {
            Call(0xedb110,{},{owner.Get(),msg});
            Check(!owner.Top());
        }
    }
    std::string Execute(bool other,const std::string& code) {
        auto& state=other?second:owner;
        blueprint32::Run(state,code);
        Check(!owner.Top() && !second.Top());
        return blueprint32::Result(state);
    }
};
} // namespace frontenddata
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return frontenddata::Cases<frontenddata::Original>(argc,argv);
}