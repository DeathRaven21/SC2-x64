#include "fresh_script.h"
#include "../scriptmotion_fixture.h"

namespace scriptmotion {
static void Play(U sim,const Trial& d) {
    float pos[]={d.x,d.z};
    Call(0x80b6f0,{0,Word(Word(sim+0x938))},{P(pos)});
    Run(d.create);
    U unit=Call(0x76ce10,{0,0,0,0,Word(sim+0x9cc)},{0})-8;
    auto state=[&](const char* code) {
        *reinterpret_cast<unsigned char*>(unit+0x18e)=0;
        if (code) Run(code);
        Run(d.sample);
        Show(Word(unit+0x358));
        Show(Word(unit+0x35c));
        Show(Word(unit+0x154));
        Show(Word(unit+0x18e)&255);
        Show(Word(unit+0x9ab)&255);
        Show(Word(unit+0x9ac)&1);
        Show(bool(Word(unit+0x758)));
        Show(bool(Word(unit+0x858)));
        U a=Word(unit+0x768);
        Show(bool(a));
        if (a) {
            Show(*reinterpret_cast<unsigned char*>(Word(a+8)+0x35));
            Show(bool(Word(Call(0xb377c0,{a}))));
            Show(bool(Word(Call(0xb37810,{a}))));
        }
    };
    if (U motion=Word(unit+0x758)) {
        Word(motion+0x30)=FloatBits(-3.25f);
        Word(motion+0x34)=FloatBits(2.5f);
        Word(motion+0x38)=FloatBits(float(d.order)/16);
    }
    state(nullptr);
    state(d.occupy);
    state(d.clear);
    state(d.select.c_str());
    state(d.activate);
    state(sea);
    state(emerge);
    state(land);
    state(air);
    state(d.activate);
}
} // namespace scriptmotion

int main(int argc,char** argv) {
    return freshscript::Cases<scriptmotion::Trial>(argc,argv,
        {0x107b930,0x107b940,
         0x107b970,0x107b980,0x107b990,0x107b9a0,0x107b9b0,
         0x81e2b0,0x81ec70,0x81f320,0x81f5f0,0x81f750,0x81f8a0,0x81f990,
         0x81fab0,0x81fbd0,0x81fcf0,0x820a50,0x820b60},scriptmotion::Play);
}
