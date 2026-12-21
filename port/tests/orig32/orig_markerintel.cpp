#include "fresh_script.h"
#include "../markerintel_fixture.h"

namespace markerintel {
static void Play(U sim,const Trial& d) {
    Run(d.create);
    U marker=Call(0x76ce10,{0,0,0,0,Word(sim+0x9cc)},{0x50000000u});
    U blank=Call(0x76ce10,{0,0,0,0,Word(sim+0x9cc)},{0x50000001u});
    Verify(marker && blank);
    float position[]={d.x,4.5f,d.z};
    std::memcpy(&Word(marker+0xa8),position,sizeof position);
    Call(0x75c730,{marker});Call(0x75c730,{blank});
    Run(d.probe);
    Show(Word(sim+0xae8)==marker+0x60);
    for (U id:{0x50000000u,0x50000001u}) {
        U e=Call(0x76ce10,{0,0,0,0,Word(sim+0x9cc)},{id});
        Verify(e);
        U intel=Word(e+0x234);
        Show(bool(intel));
        if (!intel) continue;
        for (U j=0;j<8;++j) Show(Word(e+0x158+4*j));
        for (U i=1;i<=8;++i) {
            U h=Word(intel+4*i);
            Show(bool(h));
            if (!h) continue;
            for (U offset=4;offset<=0x14;offset+=4) Show(Word(h+offset));
            Show(Word(h+0x18)&255);
        }
        for (U i=0;i<10;++i) Show(Word(intel+0x24+i)&255);
    }
}
} // namespace markerintel

int main(int argc,char** argv) {
    return freshscript::Cases<markerintel::Trial>(argc,argv,
        {0x1067c30,0x10783e0,0x77fa60,0x10784c0,0x1078610,0x7773d0,0x897a90,
         0x107b300,0x7d65a0,0x7d67a0,0x778c50,0x778df0,0x779060,0x7792d0,0x7794e0,0x779680,
         0x7799e0,0x779bd0},
        markerintel::Play);
}
