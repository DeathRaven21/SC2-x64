#include "unit_runtime.h"
#include "../physbody_fixture.h"

namespace physbody {
struct Original {
    void operator()(const Trial& t) {
        unit32::Unit unit;
        U constants[5]{},sim[0xac0/4]{},bp[0xe0/4]{};
        auto* p=t.params;
        float data[]{p[0],p[4],p[5],p[6],p[1],p[2],p[3],p[7],t.angular[0],t.angular[1],t.angular[2]};
        std::memcpy(bp+0xb0/4,data,sizeof(data));
        sim[0xab8/4]=P(constants);
        unit.words[0x19c/4]=t.body ? P(bp):0;
        unit.words[0x1ac/4]=P(sim);
        std::memcpy(unit.words+0xa0/4,t.pose,28);
        U addr=Call(0x75ed30,{0,0,0,0,unit.Entity()});
        if (!addr || addr!=unit.words[0x2ac/4] || bvser32::Word(addr)!=P(constants)) std::abort();
        Dump(reinterpret_cast<void*>(addr+4),23);
        unit.words[0xb0/4]=Bits(55);bp[0xb0/4]=Bits(2);
        if (addr!=Call(0x75ed30,{0,0,0,0,unit.Entity()})) std::abort();
        Dump(reinterpret_cast<void*>(addr+4),23);
        Call(0xbbc8a0,{},{addr});
    }
};
} // namespace physbody
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return physbody::Run<physbody::Original>(argc,argv);
}
