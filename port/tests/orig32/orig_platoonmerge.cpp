#include "cmdr_host.h"
#include "../platoon_merge_fixture.h"

namespace mergeTest {
using namespace platoon32;
struct Driver : cmdr::Original {
    U enemy[0x308/4]{0x137c9bc,0,1},other[0xf8/4]{0x1362c30},manager2[0xfc/4]{};
    U armies[3]{0,P(enemy),army},list[3]{},peers[2]{},team[8]{},order[2]{};
    U roots[4][0x44/4]{};
    Platoon group[4];
    explicit Driver(Data d) : cmdr::Original(cmdr::Scenario{4}) {
        Word(sim+0x938)=P(armies);Word(sim+0x93c)=P(armies+3);
        enemy[0x268/4]=sim;enemy[0x26c/4]=P(other);
        other[0x34/4]=P(enemy);other[0xcc/4]=sim;other[0xd4/4]=P(manager2);
        enemy[0x1e8/4]=d.Disabled(1);Word(army+0x1e8)=d.Disabled(2);
        strategy[0xac/4]=d.Difficulty(2);manager2[0xac/4]=d.Difficulty(1);
        order[0]=d.Reverse()?1:2;order[1]=3-order[0];
        team[1]=P(order);team[2]=team[3]=P(order+2);team[4]=d.Leader();
        *reinterpret_cast<unsigned char*>(platoon.Obj()+0x12f)=1;
        Word(root+0x40)=22;list[0]=platoon.Obj();
        for (U i=1;i<N;++i) {
            auto& g=group[i-1];
            auto owner=i%2?P(enemy):army;
            g.Init(world,"group","ai","pattern");
            g.At(0x34)=sim;g.At(0x128)=owner;
            g.At(0x100)=P(roots[i-1]);roots[i-1][0x40/4]=d.Plan(i);
            U unit=units[i].Obj();
            Word(unit+0x1b0)=owner;Word(unit+0x18c)=0;
            auto pos=d.Position(i);
            std::memcpy(reinterpret_cast<void*>(unit+0xb0),&pos,12);
            Call(0x8421d0,{0,0,0,0,0,1},{g.Obj(),unit});
            *reinterpret_cast<unsigned char*>(g.Obj()+0x12f)=d.Enabled(i);
            if (i%2) peers[i/2]=g.Obj(); else list[i/2]=g.Obj();
        }
        Word(army+0x2c0)=P(list);Word(army+0x2c4)=P(list+3);
        enemy[0x2c0/4]=P(peers);enemy[0x2c4/4]=P(peers+2);
    }
    ~Driver() { for (auto& p:group) p.At(0x100)=0; }
    void Query(Point p,float radius,U type) {
        for (U found:{Call(0x80ef10,{0,army},{P(&p),Bits(radius),platoon.Obj(),type}),
                      Call(0x977370,{},{P(team),army,P(&p),Bits(radius),platoon.Obj(),type})}) {
            U n=0;
            for (U i=0;i<4;++i) if (group[i].Obj()==found) n=i+1;
            Check(!found || n);
            Value(n);
        }
    }
};
} // namespace mergeTest
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    porder::Prepare();
    int result=mergeTest::Cases<mergeTest::Driver>(argc>1?std::atoi(argv[1]):512);
    porder::Finish();
    return result;
}
