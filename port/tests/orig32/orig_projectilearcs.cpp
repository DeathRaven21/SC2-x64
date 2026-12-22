#include "projectile_view.h"
#include "vector_unwind.h"
#include "../projectilearcs_fixture.h"

namespace projectileview {
static void Helpers() {
    // The original frees a spill and restores begin/end to inline storage.
    // After destruction only those two pointers remain meaningful.
    U space[4+4+1024]{};
    auto release=[&](U init,U finish,U offset,U bytes) {
        const auto obj=P(space),v=obj+offset;
        Call(init,{v});
        Check(Word(v)==v+16 && Word(v+4)==v+16 && Word(v+8)==v+16+bytes);
        Word(v+4)+=4;
        Call(finish,{0,0,0,0,obj});
        Check(Word(v)==Word(v+4));
        Word(v)=Call(0xefe00e,{},{bytes+16});
        Word(v+4)=Word(v)+bytes;
        Word(v+8)=Word(v+4)+16;
        Call(finish,{0,0,0,0,obj});
        Check(Word(v)==v+16 && Word(v+4)==v+16);
    };
    release(0xa65360,0xa65380,0,4096);
    release(0xa653f0,0xa65410,0,64);
    release(0xa64d90,0xa64db0,0,3072);
    release(0xa64d90,0xa64d10,8,3072);
    release(0xa64d90,0xa65440,16,3072);

    Check(Call(0xa64df0)==0x18eff80);
    U id=0x10000003;
    for (U i=0;i<16;++i) {
        U value=id+((i*7)&15);
        U p=Call(0xa64e30,{0,P(&value)});
        Check(p && p==Call(0xa64e30,{0,P(&value)}));
        Check(Word(p+8)==Word(p+12) && Word(p+16)==Word(p+8)+3072);
    }
    U first=0,last=0,endId=id+12;
    Call(0xa65320,{0,0,0,0,P(&id),P(&first)});
    Call(0xa65320,{0,0,0,0,P(&endId),P(&last)});
    U result=0;
    Check(Call(0xa65a50,{0,0,0,0,0,P(&result)},{first,last})==P(&result));
    Check(result==last && Word(0x18eff88)==4);
    Call(0xa64280);
    Check(!Word(0x18eff84) && !Word(0x18eff88));
}
struct Host : Scene {
    Host() { Call(0x108c5f0); }
    ~Host() {
        Call(0x10bd760);
        Check(!Word(0x18eff84) && !Word(0x18eff88));
    }
    void Step(const View& v) {
        Apply(v);
        Flag(0x18ca5e4,v.enabled);
        Word(0x15266a0)=v.color;
        Word(0x15266a4)=Bits(v.halfWidth);
        Word(0x15266a8)=U(v.interval);
        Call(0xa642c0,{},{P(session),P(&camera),P(&batch),Bits(v.fraction)});
        U head=Word(0x18eff84),node=Word(head),n=Word(0x18eff88);
        Print(n);
        for (U j=0;j<n;++j) {
            Check(node!=head && !Flag(node+0x18));
            U first=Word(node+0x20),end=Word(node+0x24),cap=Word(node+0x28);
            Record(Word(node+0x10),Word(node+0xc30),Flag(node+0xc40),
                   (end-first)/12,(cap-first)/12,reinterpret_cast<void*>(first));
            Call(0xa65d60,{0,0,P(&node)});
        }
        Check(node==head);
    }
};
} // namespace projectileview

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    projectileview::Prepare();
    projectileview::Helpers();
    vector32::Cleanup(0xa65e50,{0xa65edb});
    return projectileview::Run<projectileview::Host>(argc,argv);
}
