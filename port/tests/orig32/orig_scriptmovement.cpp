#include "fresh_script.h"
#include "../scriptmovement_fixture.h"

namespace scriptmovement {
static void Play(U sim,const Trial& d) {
    float pos[]={d.x,d.z};
    Call(0x80b6f0,{0,Word(Word(sim+0x938))},{P(pos)});
    Run(d.create);
    U unit=Call(0x76ce10,{0,0,0,0,Word(sim+0x9cc)},{0})-8;
    U attrs=Call(0x794720,{0,unit}),saved=Word(unit+0x768);
    U agent[0x100/4]{},descriptor[0x40/4]{},group[0xc0/4]{},weak[2]{};
    descriptor[8/4]=FloatBits(d.maxSpeed);
    descriptor[0x1c/4]=FloatBits(d.maxTurn);
    agent[8/4]=P(descriptor);
    *reinterpret_cast<unsigned char*>(P(group)+0xa)=0xa3;
    if (d.mode>=2) agent[0x44/4]=P(weak);
    if (d.mode==3) weak[0]=P(group);
    Word(unit+0x768)=d.mode?P(agent):0;
    for (const auto* code:{&d.turn,&d.speed,&d.finish}) {
        *reinterpret_cast<unsigned char*>(unit+0x18e)=0;
        Run(*code);
        for (U offset=0x38;offset<=0x50;offset+=4) Show(Word(attrs+offset));
        Show(Word(unit+0x18e)&255);
        for (U offset:{0xc,0x10,0x20,0x24}) Show(descriptor[offset/4]);
        Show(Word(P(group)+0xa)&255);
    }
    Word(unit+0x768)=saved;
    Run(d.live);
    Call(0x79c600,{unit});
    Show(Word(unit+0x8a0));
    U m=Word(unit+0x758);
    Verify(m);
    if (!d.mode) Word(unit+0x758)=0;
    U current[7],previous[3];
    std::memcpy(current,&Word(unit+0xa0),sizeof current);
    std::memcpy(previous,&Word(unit+0xcc),sizeof previous);
    std::memcpy(&Word(unit+0xa0),d.pose,sizeof d.pose);
    std::memcpy(&Word(unit+0xcc),d.previous,sizeof d.previous);
    Run(d.query);
    std::memcpy(&Word(unit+0xa0),current,sizeof current);
    std::memcpy(&Word(unit+0xcc),previous,sizeof previous);
    Run(d.recoil);
    Word(unit+0x758)=m;
    auto dump=[&] {
        for (U offset:{0xcc,0x30,0x3c,0x1d8})
            for (U j=0;j<3;++j) Show(Word(m+offset+4*j));
        Show(Word(m+0x1e4));Show(Word(m+0x78));Show(Word(unit+0x154));
    };
    dump();
    Run(d.ballistic);
    dump();
}
} // namespace scriptmovement

int main(int argc,char** argv) {
    return freshscript::Cases<scriptmovement::Trial>(argc,argv,
        {0x7cc720,0x7cc890,0x7cc9e0,0x7ccb50,0x7cccc0,0x7cce30,0x7ccfa0,0x7cd110,
         0x7cd280,0x7cd3b0,0x7cd5a0,0x7cd830,
         0x107b500,0x107b950,0x107b960,
         0x83a640,0x83a7d0,0x81e2b0,0x81ec70,0x81f320,0x81f5f0,0x81f750,0x81f8a0,0x81f990,
         0x81fab0,0x81fbd0,0x81fcf0,0x820a50,0x820b60},scriptmovement::Play);
}
