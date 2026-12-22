#include "spatialtree.h"
#include "../usercells_fixture.h"
#include <memory>

namespace usercells {
struct Original {
    struct Unit { U data[0x6c0/4]{}; };
    std::unique_ptr<Unit[]> units{new Unit[113]};
    U entries[113][2]{},types[2][0x7b8/4]{},vt[5]{0,0,0,0,0x5a7620};
    U field[3]{0,width+1,height+1},map=P(field),terrain[2]{0,P(&map)},outer[16]{},view[0x100/4]{};
    U db=P(view)+0x68;
    Original() {
        view[0x34/4]=P(outer);
        outer[0x34/4]=P(terrain);
        Call(0x532a30,{},{db});
        Call(0x532bf0,{0,height,0,0,db},{width});
        U* d=tree::Ptr(db);
        for (U p=d[1];p!=d[2];p+=4)
            if (*tree::Ptr(p)) tree::Original::InitMasks(tree::Ptr(*tree::Ptr(p)));
    }
    ~Original() { Call(0x532ae0,{},{db}); }
    void Add(Site s,U j) {
        auto* u=units[j].data;
        auto* type=types[s.Mobile(j)];
        type[0]=P(vt);
        type[0xdc/4]=s.ObstacleX()|(s.ObstacleZ()<<8);
        type[0x7b4/4]=s.Mobile(j);
        u[0]=0x13a094c;
        u[0x1c0/4]=0x13a09e4;
        u[0x1ac/4]=P(type);
        u[0x698/4]=s.Flags(j);
        u[0x15c/4]=s.Built(j);
        tree::Vec pos{s.PosX(j),0,s.PosZ(j)};
        std::memcpy(u+0x80/4,&pos,sizeof pos);
        if (s.Pending(j)) Call(0x532710,{P(entries[j])},{db,P(u),s.Mask(j)});
        else {
            tree::Box box{pos,pos};
            Call(0x532830,{s.Mask(j),P(u),0,0,P(entries[j])},{db,P(&box)});
        }
    }
    bool Clear(Site s,int x,int z) {
        U size=s.SizeX()|(s.SizeZ()<<8);
        std::int16_t pos[]{std::int16_t(x),std::int16_t(z)};
        return Call(0xab8290,{0,P(pos)},{P(view),P(&size)})&255;
    }
    void Remove(U j) { Call(0x5328a0,{P(entries[j])}); }
};
} // namespace usercells
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return usercells::Run<usercells::Original>(argc,argv);
}
