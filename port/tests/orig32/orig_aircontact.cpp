#include "unit_runtime.h"
#include "build_occupancy.h"
#include "../aircontact_fixture.h"

namespace aircontact {
using bvser32::Word;
struct Original {
    occupancy::Spatial terrain;
    unit32::Unit unit;
    U u=unit.Obj(),bp[0x950/4]{0x135aef0},body[24]{},hull[19]{},motion[0x200/4]{u};
    Original() {
        Word(u+0x1ac)=P(terrain.sim);Word(u+0x19c)=P(bp);
        Word(u+0x2ac)=P(body);
    }
    void Test(const Sample& t) {
        terrain.Begin(t.map);
        bp[0x2d8/4]=U(t.inWater)<<8;
        bp[0xb0/4]=Bits(2*t.extent.x);bp[0xb8/4]=Bits(2*t.extent.z);
        bp[0x744/4]=Bits(t.clearance);motion[0x48/4]=Bits(t.gap);
        Word(u+0x1dc)=t.shape?P(hull):0;
        if (t.shape==1) {
            hull[0]=0x134c5ec;
            std::memcpy(hull+13,&t.extent,12);
            std::memcpy(hull+16,&t.local,12);
        } else if (t.shape==2) {
            hull[0]=0x134c560;hull[4]=Bits(t.extent.x);
            std::memcpy(hull+5,&t.local,12);
        }
        body[1]=Bits(t.mass);
        std::memcpy(body+5,&t.inertia,12);
        std::memcpy(body+8,&t.center,12);std::memcpy(body+11,&t.position,12);
        std::memcpy(body+14,&t.rotation,16);
        std::memcpy(body+18,&t.velocity,12);std::memcpy(body+21,&t.spin,12);
        for (unsigned step=0;step<3;++step) {
            Show(Call(0x7b6670,{},{P(motion)})&255);
            for (unsigned j:{11,18,21}) { Vec v;std::memcpy(&v,body+j,12);Dump(v); }
        }
    }
};
} // namespace aircontact

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return aircontact::Cases<aircontact::Original>(argc,argv);
}