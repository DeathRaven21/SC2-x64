#include "fresh_script.h"
#include "../scriptunitstate_fixture.h"

namespace scriptunitstate {
static void Play(U sim,const Trial& d) {
    float pos[]={d.x,d.z};
    Call(0x80b6f0,{0,Word(Word(sim+0x938))},{P(pos)});
    Run(d.create);
    U unit=Call(0x76ce10,{0,0,0,0,Word(sim+0x9cc)},{0})-8;
    Verify(unit && Word(unit+0x5bc)-Word(unit+0x5b8)==2*56);
    for (U p=Word(unit+0x5b8);p!=Word(unit+0x5bc);p+=56)
        *reinterpret_cast<unsigned char*>(p+0x15)=d.order&1;
    U nav=Word(unit+0x768),stub[0xa4/4]{};
    stub[0xa0/4]=0xa1u|((d.order&1u)<<2);
    for (U agent:{0u,P(stub)}) {
        Word(unit+0x768)=agent;
        *reinterpret_cast<unsigned char*>(unit+0x18e)=0;
        Run(d.flags);
        Show(Word(unit+0x365)&255);Show(Word(unit+0x18e)&255);Show(stub[0xa0/4]);
    }
    Word(unit+0x768)=nav;
    for (const auto* code:{&d.probe,&d.finish}) {
        *reinterpret_cast<unsigned char*>(unit+0x18e)=0;
        Run(*code);
        Show(Word(unit+0x318));Show(Word(unit+0x31c));
        Show(Word(unit+0x18e)&255);
        for (U p=Word(unit+0x5b8);p!=Word(unit+0x5bc);p+=56) Show(Word(p+0x14)&255);
    }
}
} // namespace scriptunitstate

int main(int argc,char** argv) {
    return freshscript::Cases<scriptunitstate::Trial>(argc,argv,
        {0x5aeb20,0x1067a50,0x106b940,0x1068310,0x1068330,0x1068360,0x106b960,0x10683a0,0x10683c0,0x10683e0,
         0x1068090,0x10680b0,0x10680d0,0x10680f0,0x1068110,
         0x1068130,0x1068150,0x1068170,0x1068190,0x10681b0,
         0x10681d0,0x10681f0,0x1068210,0x1068230,0x1068250,
         0x1068270,0x1068290,0x10682b0,0x10682d0,0x10682f0,0xb661b0,
         0x107b390,0x107b3f0,0x7c69c0,0x7d6d90,0x7d6f40,0x81e2b0,0x81ec70,0x81f320,
         0x81f5f0,0x81f750,0x81f8a0,0x81f990,0x81fab0,0x81fbd0,0x81fcf0,0x820a50,
         0x820b60},scriptunitstate::Play);
}
