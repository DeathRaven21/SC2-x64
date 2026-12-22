#include "blueprint.h"
#include "sim_unit_map.h"
#include "../uioverlay_fixture.h"

namespace uioverlay {
using bvser32::Word;
static U __thiscall NotUnit(void*) { return 0; }
struct Original {
    script32::State ui;
    U view[0x548/4]{},units[8][0x200/4]{};
    U propVtable[4]{0,0,0,P(reinterpret_cast<void*>(NotUnit))};
    unitmap32::DB<8> map;
    Original() {
        blueprint32::Run(ui,setup);
        view[0x60/4]=P(map.head);
        view[0x64/4]=8;
        for (U i=0;i<8;++i) {
            map.nodes[i].key=ids[i];
            map.nodes[i].value=i==3?0:P(units[i]);
            units[i][0]=i==4?P(propVtable):0x13a094c;
            if (names[i]) blueprint32::Get(P(ui.wrapper),units[i]+0x1e8/4,names[i]);
        }
        for (U f:{0x1066540,0x1066560,0x108b4d0,0x108b4e0,0x108b4f0,0x108b500,0x108b510,0x108b530})
            Call(f);
        for (U group:{0x1528284,0x1528294}) {
            for (U p=Word(group+4);p;p=Word(p+16))
                std::printf("%s %s %s\n",reinterpret_cast<char*>(Word(p+4)),reinterpret_cast<char*>(Word(p+8)),
                                         reinterpret_cast<char*>(Word(p+12)));
            Call(0x500e80,{group,0,0,0,0,P(ui.wrapper)});
        }
    }
    ~Original() {
        Word(0x18ca63c)=0;
        for (U i=0;i<8;++i) if (names[i]) blueprint32::Release(units[i]+0x1e8/4);
    }
    void Show() { std::printf(" %x",view[0x544/4]); }
    void Test(U i,bool active) {
        Word(0x18ca63c)=active?P(view):0;
        blueprint32::Run(ui,"test("+std::to_string(i)+")");
        std::printf("%u %s",i,blueprint32::Result(ui).c_str());
        Show();
        Call(0x46f8c0,{},{ui.Get(),P("argument")});
        for (U f:{0xa46a40,0xa46ac0,0xa46b70,0xa46c40}) {
            Check(!Call(f,{P(ui.wrapper)}));
            Show();
        }
        Check(Call(0xa47050,{P(ui.wrapper)})==1);
        U slot=Word(ui.Get()+0x20)-8;
        Check(Word(slot)==1 && Word(slot+4)==1);
        Call(0x426690,{},{ui.Get(),2});
        Check(!ui.Top());
        std::printf("\n");
    }
};
} // namespace uioverlay
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return uioverlay::Run<uioverlay::Original>(argc,argv);
}
