#include "bvser.h"
#include "../gamewindowpaint_fixture.h"

namespace windowpaint {
using bvser32::Word;
static U reference[2],object,callback;
static void __thiscall Release(U self,U remove) {
    Check(self==P(reference) && remove==1 && !reference[1]);
    ++freed;
}
static void Inspect(U event) {
    auto w=reinterpret_cast<U*>(event);
    Check(w[0]==0x12e7010 && Call(Word(w[0]),{0,event})==0x14fdb4c);
    Check(!w[1] || w[1]==P(reference));
    Check(!w[2] || w[2]==P(&object));
    Check(!w[6] || w[6]==P(&callback));
    Show(w[1],w[2],w[3],w[4],w[5],w[6],w[7]&255,(w[7]>>8)&255);
}
struct Original {
    static void Test() {
        U slot=P(reinterpret_cast<void*>(Release)),event[8]{},copy[8]{};
        Word(0x1578144)=Type();
        Check(Call(0xca4ed0,{0,P(event)},{Id()})==P(event));
        Inspect(P(event));
        reference[0]=P(&slot);
        reference[1]=Owners();
        if (Owners()) event[1]=P(reference);
        if (trial&1) event[2]=P(&object);
        event[4]=Stamp();
        if (trial&2) event[6]=P(&callback);
        event[7]=U(bool(trial&4))|(U(bool(trial&8))<<8);
        Inspect(P(event));
        Check(Call(0xca4e10,{0,P(copy)},{P(event)})==P(copy));
        U clone=Call(Word(event[0]+16),{0,P(event)});
        Check(clone && clone!=P(event) && clone!=P(copy));
        Check(!copy[1] && !Word(clone+4) && reference[1]==Owners());
        event[3]=event[4]=event[5]=0;
        if (trial&16) Check(Call(Word(event[0]+4),{0,P(event)},{0})==P(event));
        else Call(0xca4d70,{0,P(event)});
        Check(event[0]==0x12e6734 && !event[1] && reference[1]==U(Owners()==2));
        Inspect(P(copy));
        Call(0xca4d70,{0,P(copy)});
        Inspect(clone);
        Check(Call(Word(Word(clone)+4),{0,clone},{1})==clone);
    }
};
} // namespace windowpaint

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    return windowpaint::Run<windowpaint::Original>(argc,argv);
}
