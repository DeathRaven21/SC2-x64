#include "camera_region.h"
#include "../objectivezoom_fixture.h"

namespace objectivezoom {
using camregion::Word;
struct Original : camregion::Original {
    U ownerView[16]{},view[2]{},button[0xa4/4]{},target=0;
    Original() {
        session[0x34/4]=P(ownerView);
        ownerView[0x34/4]=P(view);
        view[1]=P(map);
        Call(0x108ee50);
        Call(0x10912b0);
        Call(0x10912d0);
        Call(0x10912e0);
        for (U p=Word(0x1528298);p;p=Word(p+16)) {
            Call(bvser32::Slot(p,0),{0,p},{P(state.wrapper)});
            if (p==0x18f43d4) break;
        }
        Check(!state.Top());
    }
    ~Original() {
        Call(0x10bfed0);
        Call(0x10bee50);
    }
    void Begin() {
        Check(Word(0x18f4264)-Word(0x18f4260)==4);
        target=Word(Word(0x18f4260));
        button[0x50/4]=target;
        Word(0x18f42f4)=P(button);
    }
    void Select(int j,int i) {
        Word(0x18f42f0)=j==1 && i%13==0?U(-1):0;
        if (j==0) Call(0xbf0920,{}, {P(button)});
        else if (j==1) Call((i/10)%2?0xbf1750:0xbf2fb0);
        else {
            U event[16]{};
            event[6]=j==3?3:j==4 && i%5==0?2:1;
            reinterpret_cast<unsigned char*>(button)[0x9d]=(j!=2 || i%3!=0);
            U r=Call(j==3?0xbf33c0:0xbf3460,{},
                     {P(button),P(event),0,0,0,0,0,0,15});
            Check((r&255)==1);
        }
        std::printf(" %d",int(Word(target+188)));
    }
    void Finish() {
        camregion::Original::Finish();
        Call(0xbed810);
        Check(Word(0x18f4264)==Word(0x18f4260));
    }
};
} // namespace objectivezoom
int main(int argc,char** argv) {
    return camregion::WithCamera(argc,argv,objectivezoom::Run<objectivezoom::Original>);
}
