#include "ai_brain_lua.h"
#include "unit_runtime.h"
#include "../armyadded_fixture.h"

namespace armyadded {
using bvser32::Word;
struct Set {
    U prev=P(this),next=P(this),start=P(items),finish=P(items),cap=P(items+4),original=P(items);
    U items[4]{};
};
static_assert(sizeof(Set)==40);
struct Original {
    script32::State vm;
    aibrain32::Brain brain;
    U army[0x308/4]{0x137c9bc},a=P(army);
    U bp[3][0x64/4]{};
    unit32::Unit units[count];
    Set sets[3];
    explicit Original(U n) {
        Check(!vm.Run(script));
        if (n%11==0) Check(!vm.Run("brain.UnitAddedToArmy=false"));
        if (n%11==1) Check(!vm.Run("brain.UnitAddedToArmy=nil"));
        brain.Attach(vm,"brain");
        Word(a+0x26c)=P(brain.data);
        Word(a+0x2f4)=P(sets);Word(a+0x2f8)=Word(a+0x2fc)=P(sets+3);
        Word(a+0x300)=32;Word(a+0x304)=34;
        for (U j=0;j<3;++j) bp[j][0x5c/4]=32+j;
        for (U k=0;k<count;++k) {
            U p=units[k].Obj();
            Word(p+0x198)=Id(k);
            if (k!=n%17) Word(p+0x19c)=P(bp+k%3);
            blueprint32::Get(P(vm.wrapper),units[k].words+10,Name(k).c_str());
        }
    }
    ~Original() { for (auto& u:units) Call(0x41f710,{0,u.Obj()+0x28}); }
    void Change(U i,bool add) {
        Call(add?0x80f8c0:0x80f930,{0,a},{units[i].Obj()});
        Check(!vm.Top());
    }
    void Trace() {
        for (auto& set:sets) {
            Check(set.start==P(set.items) && set.finish<=set.cap);
            std::putchar('/');
            for (U p=set.start;p<set.finish;p+=4) std::printf("%x,",Word(Word(p)+0x190));
        }
    }
    void End() {
        Call(0x46f8c0,{},{vm.Get(),P("result")});
        std::puts(reinterpret_cast<const char*>(Call(0x41b060,{},{vm.Get(),U(-1)})));
        Call(0x426690,{},{vm.Get(),1});
    }
};
} // namespace armyadded
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    aibrain32::Setup();
    return armyadded::Cases<armyadded::Original>(argc,argv);
}
