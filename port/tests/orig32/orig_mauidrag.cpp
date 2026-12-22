#include "orig32.h"
#include "../mauidrag_fixture.h"

namespace mauitest {
static void __stdcall Pointer(U site,U capture) {
    Check(site==33);
    Capture(capture!=0);
}
static void __thiscall CancelDrag(U* self) { Cancel(self[2]); }
struct Original {
    U table[5]{},a[3]{P(table),0,1},b[3]{P(table),0,2},frame[0x144/4]{};
    Original() {
        table[4]=P(reinterpret_cast<void*>(&CancelDrag));
        frame[0x140/4]=33;
        HookJump(0x9b7070,reinterpret_cast<void*>(&Pointer));
    }
    void Set(U id,int key,bool capture) {
        U event[15]{};
        Call(0x983120,{P(event)});
        Check(!event[0] && event[2]==Bits(-1) && event[3]==Bits(-1) && !event[6] && event[14]==14);
        event[6]=U(key);
        Call(0x98d580,{0,0,0,0,id==1?P(a):id==2?P(b):0,capture?P(frame):0},{P(event)});
        U p=Call(0x98d560);
        Trace(p==P(a)?1:p==P(b)?2:0,int(Call(0x98d570)));
    }
    void Default(int key) {
        U event[15]{};
        Call(0x983120,{P(event)});
        event[6]=U(key);
        auto* drag=reinterpret_cast<U*>(Call(0xefe00e,{},{8}));
        U external[]{P(drag+1),0};
        drag[0]=0x138e244;
        drag[1]=P(external);
        Call(0x98d580,{0,0,0,0,P(drag),0},{P(event)});
        Call(0x98d330,{0,P(drag)},{Bits(1),Bits(2)});
        Call(0x98d320,{0,P(drag)},{P(event)});
        Call(0x98d340,{0,P(drag)},{P(event)});
        Check(!external[0] && !external[1]);
        Trace(Call(0x98d560)!=0,int(Call(0x98d570)));
    }
};
} // namespace mauitest

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return mauitest::Cases<mauitest::Original>(argc,argv);
}
