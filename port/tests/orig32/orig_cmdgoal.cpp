#include "unit_runtime.h"
#include "../cmdgoal_fixture.h"

namespace cmdgoal {
using bvser32::Word;
struct Original {
    unit32::Unit unit;
    U bp[0x800/4]{},army[0x198/4]{};
    U heights[3]{0,17,9};
    U map[6]{P(heights),0,2,1,14,6};
    explicit Original(const Data& d) {
        bp[0xdc/4]=d.sizes[0];
        bp[0xec/4]=d.sizes[1];
        std::memcpy(bp+0x784/4,d.physics,16);
        Word(unit.Obj()+0x19c)=P(bp);
        std::memcpy(reinterpret_cast<void*>(unit.Obj()+0xb0),d.pos,12);
        *reinterpret_cast<unsigned char*>(unit.Obj()+0x18f)=d.alternate;
        army[0x194/4]=d.flag;
    }
    void Trace(const Data& d) {
        std::printf("%u",Call(0x80b870,{0,P(army)})&255);
        for (U f:{0u,1u}) std::printf("%u",Call(0x703600,{P(map),0,P(d.pos)},{Bits(d.margin),f})&255);
        U cell=0;
        U fp=Call(0x75e4b0,{0,unit.Entity()});
        std::printf("%x",fp-P(bp));
        Call(0x63d530,{0,fp,P(d.pos)},{P(&cell)});
        Dump(&cell,4);
        U goal[9]{};
        Call(0x6666c0,{P(goal)},{cell});
        Dump(goal,sizeof goal);
        Call(0x6d9f30,{0,P(d.other),P(d.area)},{P(goal)});
        Dump(goal,sizeof goal);
        float skirt[4]{};
        Call(0x7992e0,{0,0,0,0,unit.Obj(),P(skirt)});
        Dump(skirt,sizeof skirt);
    }
};
} // namespace cmdgoal
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return cmdgoal::Cases<cmdgoal::Original>(argc,argv);
}
