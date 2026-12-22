#include "blueprint_types.h"
#include "script_state.h"
#include "../uienumrefs_fixture.h"

namespace uienumrefs {
using bvser32::Word;
struct Original {
    U types[7]{};
    Original() {
        bvser32::Redirect();
        for (U f:{0xb5d550,0x1069a20,0x1069a40,0x106afa0,0x106afc0,0x106b1a0,0x106b1c0,
                  0x106b7b0,0x106b7d0,0x106be30,0x106be50,0x108b180,0x108e830,0xb661b0}) Call(f);
        const U descriptors[]{0x153deec,0x153cf60,0x153edcc,0x1539cb0,0x153cbe8,0x156e9cc,0x156ea08};
        for (U j=0;j<7;++j) types[j]=bptest::Describe(descriptors[j],4);
    }
    ~Original() {
        for (U f:{0x10bea30,0x10bc990,0x10a4450,0x10a4440,0x10a3aa0,0x10a3a90,
                  0x10a2f30,0x10a2f20,0x10a2c20,0x10a2c10,0x10a0940,0x10a0930}) Call(f);
    }
    void Test(U k,U value,bool empty) {
        const U entries[]{0xa49280,0xa492b0,0xa49530,0xa49650,0xa49800,0xa49830,0xa49850};
        U ref[3]{~0u,0,0xdecafbad},arg=empty?0:P(&value);
        Word(0x18ca5cc)=value;
        Check(Call(entries[k],{arg,0,0,0,P(ref)})==P(ref));
        Check(ref[0]==(k==5?0x18ca5cc:arg) && ref[1]==types[k] && ref[2]==0xdecafbad);
        if (ref[0]) std::printf(" %x",Word(ref[0]));
        else std::printf(" -");
    }
};
} // namespace uienumrefs
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return uienumrefs::Run<uienumrefs::Original>(argc,argv);
}
