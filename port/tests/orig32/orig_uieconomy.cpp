#include "blueprint.h"
#include "../uieconomy_fixture.h"

namespace uieconomy {
using bvser32::Word;
struct Original {
    script32::State vm;
    U view[0x4c4/4]{},army[3][0xd8/4]{},slots[4]{};
    Original() {
        bvser32::Redirect();
        for (U f:{0xb5d550,0x106be30,0x106be50,0xb661b0}) Call(f);
        auto type=bvser32::Lookup(0x153edcc);
        Check(type && Call(bvser32::Slot(type,8),{0,type})==type);
        for (U f:{0x1066560,0x108b230,0x108b240,0x108b250}) Call(f);
        for (U p=Word(0x1528298);p;p=Word(p+16))
            std::printf("%s %s %s\n",reinterpret_cast<char*>(Word(p+4)),reinterpret_cast<char*>(Word(p+8)),
                                     reinterpret_cast<char*>(Word(p+12)));
        Call(0x500e80,{0x1528294,0,0,0,0,P(vm.wrapper)});
        view[0x408/4]=P(slots);
        for (U k=0;k<3;++k) slots[k]=P(army[k]);
    }
    ~Original() {
        Word(0x18ca63c)=0;
        Call(0x10a4450);
        Call(0x10a4440);
    }
    std::string Run(Trial t) {
        Word(0x18ca63c)=t.Session()?P(view):0;
        view[0x4c0/4]=t.Focus();
        for (U a=0;a<3;++a) {
            for (U k=0;k<21;++k) army[a][0x80/4+k]=t.Word(a,k);
            army[a][0xd4/4]=t.Sharing(a);
        }
        blueprint32::Run(vm,script);
        return blueprint32::Result(vm);
    }
    U Read(const char* name) {
        U L=vm.Get();
        Call(0x46f8c0,{},{L,P(name)});
        Check(Word(Word(L+0x20)-8)==3);
        U bits=Word(Word(L+0x20)-4);
        Call(0x426690,{},{L,1});
        return bits;
    }
};
} // namespace uieconomy
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return uieconomy::Cases<uieconomy::Original>(argc,argv);
}
