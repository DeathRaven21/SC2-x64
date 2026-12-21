#include "orig32.h"
#include "../flightnav_fixture.h"

namespace flightnav {
struct Grid {
    H w=dim,h=dim;
    U spare=0,origin=0;
    Byte* data=nullptr;
};
struct Original {
    U agent[0x100/4]{},group[0xb0/4]{},handle=P(group),slots[3][16]{};
    Grid region,cost;
    U sim[0x940/4]{},map[0x1540/4]{},heights[3]{0,dim,dim};
    U regions=P(&region),costs=P(&cost),r=P(&regions),c=P(&costs);
    U grids[5]{0,P(&r),P(&r)+4,P(&c),P(&c)+4},owner=P(grids);
    Original() {
        *reinterpret_cast<U*>(0x18ca52c)=P(sim);
        sim[0x8d0/4]=P(map);map[0]=P(heights);sim[0x92c/4]=P(&owner);
    }
    void Test(Data& t) {
        std::memcpy(agent+3,&t.pos,8);
        agent[0x40/4]=t.manual;
        std::memcpy(agent+0x58/4,&t.face,8);
        std::memcpy(agent+0x60/4,&t.goal,8);
        agent[0x4c/4]=U(t.autoFacing)<<8;agent[0x48/4]=2;
        agent[0x44/4]=t.grouped?P(&handle):0;
        group[2]=U(t.formation)<<16;group[0x4c/4]=t.placement;
        group[0x84/4]=P(slots);
        std::memcpy(slots[2]+7,&t.previous,8);std::memcpy(slots[2]+9,&t.slot,8);
        slots[2][13]=U(t.active)<<8;
        Pair goal{1,2},facing{3,4};
        Show(Call(0xb378d0,{0,0,0,0,P(agent)},{P(&goal),P(&facing)})&255);
        Print(goal);Print(facing);Show(agent[0x58/4]);Show(agent[0x5c/4]);

        heights[0]=P(t.heights);region.data=t.region;cost.data=t.cost;
        map[0x1534/4]=t.water;map[0x1538/4]=Bits(t.level);
        *reinterpret_cast<Byte*>(0x18ca50d)=t.check;
        U cell=U(t.site.x)|(U(t.site.z)<<16);
        Show(Call(0x83b3e0,{},{P(&cell)})&255);Show(cell&65535);Show(cell>>16);
        Show(Call(0x83b890,{},{P(&t.site)})&255);Print(t.site);
    }
};
} // namespace flightnav

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return flightnav::Cases<flightnav::Original>(argc,argv);
}