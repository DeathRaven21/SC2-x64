#include "fresh_script.h"
#include "../scriptattributes_fixture.h"

namespace scriptattributes {
static void Play(U sim,const Trial& d) {
    float pos[]={d.x,d.z};
    Call(0x80b6f0,{0,Word(Word(sim+0x938))},{P(pos)});
    Run(d.create);
    U unit=Call(0x76ce10,{0,0,0,0,Word(sim+0x9cc)},{0})-8;
    U attrs=Call(0x794720,{0,unit}),transport=Word(unit+0x864);
    Verify(bool(transport)==d.carrier);
    U value=FloatBits(float(d.order)*.25f);
    Call(0x7c0000,{unit,0,0,0,0,0,value});
    Show(Word(attrs+0xa0));
    *reinterpret_cast<unsigned char*>(unit+0x366)=d.order%7==1;
    if (transport) {
        Word(transport+0x2c)=2;
        Word(transport+0x30)=1;
    }
    for (const auto* code:{&d.probe,&d.finish}) {
        *reinterpret_cast<unsigned char*>(unit+0x18e)=0;
        Run(*code);
        for (U offset:{0x6c,0x80,0x94,0x9c,0xa0}) Show(Word(attrs+offset));
        Show(Word(unit+0x18e)&255);
        Show(Word(attrs+0xa4));
        Show(Word(attrs+0x34));Show(Word(unit+0x330));Show(Word(unit+0x310));
        if (transport) {
            Show(Call(0x6a6700,{0,transport}));
            Show(Call(0x6a66f0,{0,transport}));
        }
    }
    if (transport) Word(transport+0x2c)=Word(transport+0x30)=0;
}
} // namespace scriptattributes

int main(int argc,char** argv) {
    return freshscript::Cases<scriptattributes::Trial>(argc,argv,
        {0x7c2700,0x7c2860,0x7c2b60,0x7c9ee0,0x7ca070,
         0x107b4c0,0x107b840,0x107b850,0x107b9c0,0x107b9d0,0x107b9e0,0x107b9f0,0x107bb10,0x107bb20,0x107bb30,
         0x107bb40,0x107bd10,0x107bd20,0x107bd30,0x81e2b0,0x81ec70,0x81f320,0x81f5f0,0x81f750,0x81f8a0,0x81f990,
         0x81fab0,0x81fbd0,0x81fcf0,0x820a50,0x820b60},scriptattributes::Play);
}
