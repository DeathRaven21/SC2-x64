#include "skirm_resource.h"

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    skirmres::Register();
    using namespace skirmres;
    U empty[0x78/4]{},budget[0x34/4]{};
    Check(Call(0x9533e0,{},{P(empty)})==P(empty));
    Check(empty[4]==0 && empty[7]==0);
    Call(0x9534a0,{P(empty)+8});
    Call(0x9534d0,{P(empty)+20});
    Check(Call(0x952ee0,{},{P(budget)})==P(budget));
    for (U offset:{8,20,32}) Call(0x952fa0,{P(budget)+offset});
    U ptr=Call(0xefe00e,{},{0x34});
    Check(Call(0x952ee0,{},{ptr})==ptr);
    Call(0x9537c0,{0,0,0,0,ptr});
    U ids[8]{};
    ids[0]=Call(0xefe00e,{},{4});
    bvser32::Word(ids[0])=P(ids);
    for (U i=0;i<17;++i) Call(0x958bf0,{P(ids)},{P(&i)});
    Check(ids[7]==17);
    Call(0x9550e0,{P(ids)});
    Check(!ids[4] && !ids[5] && !ids[7]);
    return Run<Original>(argc,argv);
}
