#include "unit_methods.h"
#include "../unitsupply_fixture.h"

namespace unitsupply {
using namespace unitmethods32;
struct Original : Scene {
    Sim sim;
    U army[0x310/4]{0x137c9bc},bp[0x5a0/4]{},target[0x80/4]{},motion[2]{};
    category32::Category* cats[3]{
        reinterpret_cast<category32::Category*>(P(army)+0x1c0),
        reinterpret_cast<category32::Category*>(P(bp)+0x578),
        reinterpret_cast<category32::Category*>(u+0x698)
    };
    Original() : Scene(init) {
        Call(0xecd720,{},{vm.Get(),P(&sim)});
        sim.rules.reply=P(target);
        Word(u+0x19c)=P(bp);
        Word(u+0x1b0)=P(army);
        Word(u+0x758)=P(motion);
        for (auto* cat:cats) cat->Init();
    }
    ~Original() {
        Call(0xecd720,{},{vm.Get(),0});
        for (auto* cat:cats) cat->Reset();
    }
    void Play(const Trial& t) {
        target[0x5c/4]=t.ordinal;
        for (U j=0;j<3;++j) {
            auto& c=*cats[j];
            c.Reset();
            c.Init();
            c.helper=P(&sim.rules);
            c.Add(244+j);
            if (t.mask>>j&1) c.Add(t.ordinal);
        }
        motion[1]=floats::Bits(t.use);
        Word(u+0x324)=floats::Bits(t.ratio);
        Sample();
        std::printf("%s %08x %08x\n",sim.rules.lookup.c_str(),motion[1],Word(u+0x324));
    }
};
} // namespace unitsupply
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    unitmethods32::Prepare();
    unitmethods32::Register({0x107bc30,0x107bc50,0x107bc60,0x107bc70,0x107bc80});
    return unitsupply::Run<unitsupply::Original>(argc,argv);
}
