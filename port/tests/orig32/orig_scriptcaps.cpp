#include "fresh_script.h"
#include "../scriptcaps_fixture.h"

namespace scriptcaps {
static void Play(U sim,const Trial& d) {
    float pos[]={d.x,d.z};
    Call(0x80b6f0,{0,Word(Word(sim+0x938))},{P(pos)});
    Run(d.create);
    U unit=Call(0x76ce10,{0,0,0,0,Word(sim+0x9cc)},{0})-8;
    U attrs=Call(0x794720,{0,unit});
    for (auto* code:d.steps) {
        *reinterpret_cast<unsigned char*>(unit+0x18e)=0;
        Run(code);
        Show(Word(attrs+0xa8));
        Show(Word(attrs+0xac));
        Show(Word(unit+0x18e)&255);
    }
    Word(unit+0x314)=d.order*0x9e3779b9u;
    for (auto* code:d.controls) {
        *reinterpret_cast<unsigned char*>(unit+0x18e)=0;
        Run(code);
        Show(Word(unit+0x314));Show(Word(attrs+0xb0));Show(Word(unit+0x360)&255);
        Show(Word(unit+0x18e)&255);
    }
    U agent=Word(unit+0x768);
    Verify(agent);
    *reinterpret_cast<unsigned char*>(unit+0x18e)=0;
    auto sample=[&](const char* code) {
        Run(code);
        Show(Word(agent+0x98));
        Show(Word(agent+0x9c));
        Show(Word(unit+0x18e)&255);
    };
    sample(d.push);
    sample(d.shift);
    Word(unit+0x768)=0;
    sample(d.shift);
    Word(unit+0x768)=agent;
}
} // namespace scriptcaps

int main(int argc,char** argv) {
    return freshscript::Cases<scriptcaps::Trial>(argc,argv,
        {0x107b580,0x107b590,0x107b5a0,
         0x107b510,0x107b520,0x107b530,0x107b540,0x107b550,0x107b560,0x107b570,
         0x7c88e0,0x7c8a70,0x7c8c00,0x7c8d50,0x7c8ee0,0x7c9070,0x7c9250,0x7c93e0,0x7c9530,
         0x81e2b0,0x81ec70,0x81f320,0x81f5f0,0x81f750,0x81f8a0,0x81f990,
         0x81fab0,0x81fbd0,0x81fcf0,0x820a50,0x820b60},scriptcaps::Play);
}
