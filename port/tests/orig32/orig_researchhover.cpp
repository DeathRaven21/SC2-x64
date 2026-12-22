#include "frontend_scene.h"
#include "../researchhover_fixture.h"

namespace researchhover {
using frontend32::Byte;
using bvser32::Word;
using frontend32::Check;
static void __cdecl HideScene(U address) {
    Check(address==Word(0x18f4590));
    Hidden();
}
struct Original {
    frontend32::Control controls[10];
    frontend32::Scene tree,tip;
    U children[2]{};
    explicit Original(int i) {
        tree.Reset(true,true);
        tip.Reset(i&2,i&4);
        Word(0x18ca66c)=reinterpret_cast<U>(HideScene);
        Byte(0x18ca540)=(i&17)!=0;
        Word(0x18f458c)=tree.Address();
        Word(0x18f4590)=(i&16)?0:tip.Address();
        for (unsigned k=0;k<10;++k) {
            auto& e=controls[k];
            e.Init(names[k]);
            Word(e.Address()+0x50)=k;
            e.Flag(0x78)=(unsigned(i)*1664525u+1013904223u)>>k&1;
            tree.Add(e);
        }
        for (unsigned j=0;j<2;++j) {
            U p=controls[j?8:3].Address();
            children[j]=controls[8+j].Address();
            Word(p+0x28)=P(children+j);
            Word(p+0x2c)=P(children+j+1);
        }
        Word(0x18f4714)=P(tree.items);
        Word(0x18f4718)=P(tree.items+8);
        Word(0x18f46e0)=(i&32)?controls[0].Address():0;
    }
    void State() {
        U mask=0;
        for (auto& e:controls) mask=2*mask+e.Flag(0x78);
        U panel=Call(0xbf8060),tooltip=Call(0xbf8070),current=Word(0x18f46e0);
        Check(panel==tree.Address() && (!tooltip || tooltip==tip.Address()));
        std::printf("%d%d%d:%d:%x ",!!panel,!!tooltip,tip.Visible(),
                    current?int(Word(current+0x50)):-1,mask);
    }
    void Select(int k) { Call(0xc002f0,{},{controls[k].Address()}); }
    void Clear(int k) { Call(0xc00440,{},{k<3?controls[k].Address():0}); }
    bool Hide(bool dispatch) {
        if (dispatch) {
            U event[16]{};
            return frontend32::Dispatch(0xc02980,controls[0],event,"long string argument");
        }
        Call(0xc00220);
        return true;
    }
};
}
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    frontend32::Prepare();
    frontend32::focus=[](unsigned p){researchhover::Focused(bvser32::Word(p+0x50));};
    return researchhover::Run<researchhover::Original>(argc,argv);
}
