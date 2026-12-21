#include "unit_runtime.h"
#include "../navdest_fixture.h"

namespace navdest {
using bvser32::Word;
struct Point2 { U x,z; };
struct Original {
    unit32::Unit unit;
    U agent[0x70/4]{},group[2]{},nav[0x88/4]{},bp[0xfc/4]{},cmd[0x144/4]{};
    int area[4];
    bool air;
    explicit Original(const Data& d) : air(d.air) {
        nav[0]=air?0x13659d4:0x136593c;
        nav[0x58/4]=unit.Obj();
        nav[0x60/4]=d.status;
        nav[0x78/4]=d.cell;
        nav[0x84/4]=1;
        std::memcpy(nav+(air?0x78:0x6c)/4,d.goal,12);
        Word(unit.Obj()+0x19c)=P(bp);
        bp[0xdc/4]=0x502;
        bp[0xec/4]=0x403;
        *reinterpret_cast<unsigned char*>(unit.Obj()+0x18f)=d.alt;
        Word(unit.Obj()+0x768)=d.agent?P(agent):0;
        std::memcpy(reinterpret_cast<void*>(unit.Obj()+0xb0),d.point,12);
        agent[0x40/4]=0x12345600|d.flags;
        agent[0x44/4]=P(group);
        group[0]=d.group?P(nav):0;
        cmd[0x124/4]=2;
        std::memcpy(cmd+0x130/4,d.goal,12);
        std::memcpy(area,d.area,16);
    }
    U Slot(U i) const { return Word(nav[0]+i); }
    Point2 Goal() const {
        Point2 p{};
        Call(Slot(0x34),{0,P(nav)},{P(&p)});
        return p;
    }
    U Cell() const {
        U cell=0;
        Call(Slot(0x38),{0,P(nav)},{P(&cell)});
        return cell;
    }
    Point2 Point() const {
        Point2 p{};
        Call(0x83aa80,{0,unit.Obj(),0,0,P(area)},{P(&p)});
        return p;
    }
    U Target() const {
        U cell=0;
        Call(0x7f40f0,{0,unit.Obj(),P(cmd),0,P(&cell)});
        return cell;
    }
    void Move(bool on) { Call(Slot(0x44),{0,P(nav)},{U(on)}); }
    U Flags() const {
        if ((agent[0x40/4]>>8)!=0x123456) std::abort();
        return (agent[0x40/4]&255)|((Call(Slot(0x48),{0,P(nav)})&255)<<8)|
               ((Call(Slot(0x4c),{0,P(nav)})&255)<<9)|(nav[0x84/4]<<10);
    }
};
} // namespace navdest
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return navdest::Cases<navdest::Original>(argc,argv);
}
