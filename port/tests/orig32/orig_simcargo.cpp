#include "simload_original.h"
#include "../simcargo_fixture.h"

namespace simcargo {
struct Client : World {
    using World::World;
    void Unload(Selection selection,Cell goal) {
        auto& parent=drive.command[1];
        parent.result=0;
        drive.Schedule(P(&parent),P(drive.commandVT),0x980);
        Word(c+0x110)=v+8;Word(c+0x104)=c+0x114;
        if (selection==ThisUnit) { Word(c+0x110)=u+8;Word(c+0x114)=v+8;Word(c+0x104)=c+0x118; }
        if (selection==OtherCarrier) {
            auto guest=drive.game.u[2].Obj();
            unit32::SetupEntity(guest+8,true);
            Word(guest+0x77c)=u+4;
            Word(c+0x114)=guest+8;Word(c+0x104)=c+0x118;
        }
        if (selection==Blocked) Word(u+0x35c)=7;
        if (selection==Reposition) {
            U rect[]{1,1,14,32};
            Call(0x83bf90,{0,P(rect),0,0,0,grid-40},{1});
        }
        if (selection==Fixed) Word(v+0x758)=0;
        Word(c+0x98)=selection==All?26:27;
        Word(c+0x128)=0;Word(c+0x124)=2;
        Word(c+0x130)=Bits(goal.x+.5f);Word(c+0x138)=Bits(goal.z+.5f);
        if (selection==Linked) {
            int area[9]{goal.x,goal.z,goal.x+1,goal.z+1};
            U task=Call(0x6fca20,{},{P(&parent),P(area),c+0xf8,c});
            Check(task && Word(task+0xa8)==c+4);
        } else Check(Call(0x6d3f30,{},{P(&parent),v,c})!=0);
    }
};
} // namespace simcargo
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    cmdbuild32::Register();
    for (unsigned f:{0xb5ec70,0x10662a0,0x10662b0,0x107ccb0,0x107d410,0xb661b0,0x1066630,0x10671e0,
                     0x1098040,0x1098090,0x1098220}) Call(f);
    Call(0x1074bb0); // initialize the distance limit for pickup and drop searches
    simdrive::Setup(true);
    std::uint32_t blank[0xb0/4]{};
    simcargo::Check(Call(0x6fc470,{0,0,0,0,P(blank)})==P(blank));
    for (unsigned i=0x30;i<=0x54;i+=4) simcargo::Check(!blank[i/4]);
    for (unsigned i:{0x58,0x80}) simcargo::Check(blank[(i+8)/4]==blank[(i+12)/4]);
    simcargo::Check(!blank[0xa8/4] && !blank[0xac/4]);
    Call(0x6d3e00,{},{P(blank)});
    int result=simcargo::Run<simcargo::Client>(argc,argv);
    for (unsigned f:{0x109bca0,0x109bc40}) Call(f);
    cmdbuild32::Finish();return result;
}
