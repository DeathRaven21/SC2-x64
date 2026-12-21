#include "unit_methods.h"
#include "../unitactivity_fixture.h"

namespace unitactivity {
using namespace unitmethods32;
struct Original : Scene {
    U queue[11]{},items[4]{},cmd[0x178/4]{},agent[0xf8/4]{};
    Original() : Scene(init) { queue[4]=P(items);items[2]=P(cmd)+4; }
    void Play(const Trial& t) {
        Word(u+0x75c)=t.queue?P(queue):0;
        queue[5]=P(items)+(t.queue>=2?16:0);
        items[0]=t.queue==3?P(cmd)+4:0;
        Word(u+0x738)=t.caps;Word(u+0x73c)=t.toggles;
        Word(u+0x768)=t.mode?P(agent):0;
        Word(u+0x35c)=t.path;
        Word(u+0x300)=t.inv;Word(u+0x304)=t.stun;
        Word(u+0x310)=t.experience;
        Word(u+0x318)=t.base;Word(u+0x31c)=t.mask;
        auto byte=[](U p)->unsigned char& { return *reinterpret_cast<unsigned char*>(p); };
        for (U j=3;j<=7;++j) byte(u+0x360+j)=(t.mask>>j)&1;
        byte(u+0x18e)=0;
        auto a=P(agent);
        byte(a+0xa0)=t.mask;byte(a+0x21)=t.base;
        Word(a+0x3c)=floats::Bits(-2.125f);
        Sample();
        Show(Word(u+0x300),Word(u+0x304),Word(u+0x318),Word(u+0x31c),byte(u+0x363),byte(u+0x364),
             byte(u+0x366),byte(u+0x367),byte(u+0x18e),byte(a+0xa0),byte(a+0x21),Word(a+0x3c));
    }
};
} // namespace unitactivity
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    unitmethods32::Prepare();
    unitmethods32::Register({0x107b320,0x107b330,0x107b340,0x107b360,0x107b370,0x107b380,0x107b3e0,
                             0x107b400,0x107b410,0x107b420,0x107b430,0x107b490,0x107b4a0,0x107b4b0,0x107b4d0});
    return unitactivity::Run<unitactivity::Original>(argc,argv);
}
