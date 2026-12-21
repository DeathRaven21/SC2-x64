#include "fresh_script.h"
#include "../entitysensors_fixture.h"

namespace entitysensors {
static void Play(U sim,const Trial& d) {
    float pos[]={d.x,d.z};
    Call(0x80b6f0,{0,Word(Word(sim+0x938))},{P(pos)});
    Run(d.probe);
    U e=Call(0x76ce10,{0,0,0,0,Word(sim+0x9cc)},{0});
    Verify(e);
    auto state=[&] {
        Show(Word(sim+0xae8)==e+0x60);
        for (U j=0;j<8;++j) Show(Word(e+0x158+4*j));
        for (U j=1;j<=8;++j) {
            auto sensor=Word(Word(e+0x234)+4*j);
            Show(sensor ? Word(sensor+0x10):0);
            Show(sensor ? Word(sensor+0x1c):0);
        }
        for (U off:{0x370u,0x38cu}) Name(platoon32::Text(e-8+off));
    };
    state();
    // Isolate the notification for a channel without a position handle.
    U link=e+0x60,prev=Word(link),next=Word(link+4);
    Word(prev+4)=next;
    Word(next)=prev;
    Word(link)=Word(link+4)=link;
    Run(d.missing);
    Verify(Word(sim+0xae8)==link);
    Run(d.finish);
    state();
}
} // namespace entitysensors

int main(int argc,char** argv) {
    return freshscript::Cases<entitysensors::Trial>(argc,argv,
        {0x1067c30,0x1067a50,0xb661b0,0x10783e0,0x10797a0,0x107b070,0x10797c0,0x107b090,
         0x107d670,0x107d7d0,0x778c50,0x778df0,0x779060,0x7792d0,0x7794e0,0x779680,
         0x7799e0,0x779bd0,
         0x107b0b0,0x107ba80,0x107ba90,0x107baa0,0x81e2b0,0x81ec70,0x81f320,0x81f5f0,0x81f750,
         0x81f8a0,0x81f990,0x81fab0,0x81fbd0,0x81fcf0,0x820a50,0x820b60},entitysensors::Play);
}
