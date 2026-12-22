#include "bvser.h"
#include "../userdbowners_fixture.h"

namespace userdbowners {
using bvser32::Word;
struct Original {
    bool research;
    U owner=0;
    U weak[24][2]{};
    Original(bool isResearch,U source,bool create):research(isResearch) {
        U p=0;
        if (create) {
            p=Call(0xefe00e,{},{0xcc0});
            Check(p && Call(research?0xad1920:0xaa8380,{},{p,source})==p);
        }
        Call(research?0xa8ffc0:0xa8ff80,{P(&owner),p});
        Check(owner==p && Call(research?0xa8fff0:0xa8ffb0,{P(&owner)})==p);
    }
    void Watch(U index,U key,bool predicted,U beat) {
        U constant[15]{key,beat,research?beat*2u+3:0x3f800000};
        constant[14]=15;
        if (!research) Call(0x405770,{0,P(constant+8)},{P("user command database"),21});
        U cmd=Call(research?0xad1af0:0xaa8550,{0,owner},{P(constant),predicted,beat});
        if (!research) Call(0x4034a0,{0,P(constant+8)});
        Check(cmd && cmd==Call(research?0xad1c20:0xaa8690,{0,0,0,0,owner},{key}));
        weak[index][0]=cmd;
        weak[index][1]=Word(cmd);
        Word(cmd)=P(weak[index]);
    }
    void Describe() {
        std::printf(" %u",owner?Word(owner+0xcbc):~0u);
        for (auto& link:weak) if (link[0]) std::printf(" %x",Word(link[0]+(research?4:0xb0)));
    }
    void Release() { Call(research?0xa8ffd0:0xa8ff90,{P(&owner)}); }
    void Validate() { for (auto& link:weak) Check(!link[0] && !link[1]); }
};
} // namespace userdbowners
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    return userdbowners::Run<userdbowners::Original>(argc,argv);
}
