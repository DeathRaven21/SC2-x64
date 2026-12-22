#include "platoon_order_host.h"
#include "../movenear_fixture.h"

namespace porder {
struct Near : Original {
    U root,task;
    explicit Near(NearCase t) : Original(t.Scene()) {
        for (int j=0;j<N;++j) {
            Point p=t.Position(j);
            std::memcpy(reinterpret_cast<void*>(units[j].Obj()+0xb0),&p,12);
        }
        root=Call(0xefe00e,{},{0x44});
        Check(Call(0x9008f0,{0,platoon.Obj()},{root})==root);
        platoon.At(0x100)=root;
        auto p=t.Goal();
        Call(0x8d3ab0,{},{root,Bits(p.x),Bits(p.y),Bits(p.z),t.Squad(),Bits(t.Radius())});
        task=Word(Word(root+12)+16);
        Check(Word(task)==0x13857a4 && Word(task+0x1c)==platoon.Obj());
        for (U off=0x40;off<=0x50;off+=4) Value(Word(task+off));
    }
    void Step(int phase) {
        Word(task+0x24)=phase;
        Value(Call(0x8d37d0,{0,task}));
        Value(Word(task+0x24));
        Value((Word(task+0x34)-Word(task+0x30))/8);
    }
    ~Near() {
        Call(0x900960,{0,root},{1});
        platoon.At(0x100)=0;
    }
};
} // namespace porder

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    porder::Prepare();
    int result=porder::NearCases<porder::Near>(argc>1?std::atoi(argv[1]):1024);
    porder::Finish();
    return result;
}
