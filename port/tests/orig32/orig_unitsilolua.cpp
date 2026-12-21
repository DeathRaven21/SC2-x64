#include "unit_methods.h"
#include "../unitsilolua_fixture.h"

namespace unitsilolua {
using namespace unitmethods32;
struct Original : Scene {
    U silo[16]{0x13676f0,u};
    Original() : Scene(init) {
        if (Call(0x68de30,{},{P(silo)})!=P(silo)) std::abort();
        silo[1]=u;
    }
    ~Original() { Call(0x68dea0,{0,P(silo)},{0}); }
    void Play(const Trial& t) {
        Word(u+0x860)=t.present ? P(silo):0;
        Word(u+0x9b0)=0;
        for (U j=0;j<3;++j) silo[3+3*j]=t.ammo[j];
        Word(u+0x18c)=0;
        Word(u+0x360)=1;
        Word(u+0x31c)=1<<12;
        Word(u+0x330)=0x3f000000;
        silo[14]=t.ammo[1]%4;
        Sample();
        std::printf("%x %x %x %x %x ",silo[14],Word(u+0x18c),Word(u+0x360),
                    Word(u+0x31c),Word(u+0x330));
        std::printf("%08x %08x %08x %u\n",silo[3],silo[6],silo[9],Word(u+0x9b0)>>16&255);
    }
};
} // namespace unitsilolua
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    unitmethods32::Prepare();
    unitmethods32::Register({0x107b480,0x107bb50,0x107bb60,0x107bb70,0x107bb80,0x107bb90,0x107bba0,
                             0x107bbb0,0x107bbc0,0x107bbd0});
    return unitsilolua::Run<unitsilolua::Original>(argc,argv);
}
