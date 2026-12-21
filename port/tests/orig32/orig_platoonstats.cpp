#include "platoon_order_host.h"
#include "unit_weapon.h"
#include "../platoon_stats_fixture.h"

namespace platStats {
using namespace platoon32;
struct Original : porder::Original {
    U guns[N]{},attackers[N][0xb0/4]{};
    weaponunit32::Weapon weapons[N];
    explicit Original(Case q) : porder::Original(Trial{q.i}) {
        q.Fill(terrain);
        *reinterpret_cast<std::uint8_t*>(0x18ca50d)=q.Checks();
        map[0x1534/4]=q.Water();map[0x1538/4]=Bits(q.Sea());
        for (int i=0;i<N;++i) {
            U bp=types[i].Obj();
            Word(bp+0x260)=Bits(q.Guard(i));
            Word(bp+0x3fc)=U(q.Threat(i,0));
            Word(bp+0x418)=U(q.Threat(i,1));
            Word(bp+0x404)=U(q.Threat(i,2));
            auto* a=attackers[i];
            Word(units[i].Obj()+0x848)=P(a);
            a[0]=0x1367f84;a[0x40/4]=units[i].Obj();
            a[0x90/4]=P(guns+i);a[0x94/4]=P(guns+i+1);
            guns[i]=weapons[i].Obj();
            Word(guns[i]+0x10c)=q.Enabled(i);
            Word(guns[i]+0xc4)=Bits(q.Radius(i));
        }
    }
    void Compare() {
        Value(CallSSE(0x842c00,{0,0,0,0,0,platoon.Obj()}));
        Value(CallSSE(0x842c50,{0,0,0,0,0,platoon.Obj()}));
        for (int i=-1;i<=11;++i) Value(Call(0x842cc0,{0,platoon.Obj()},{U(i)})&65535);
    }
    void Resolve(int x,int z,int size) {
        U cell=std::uint16_t(x)|(U(z)<<16);
        Value(Call(0x83b6a0,{},{P(&cell),U(size)})&255);
        Value(std::int16_t(cell));Value(std::int16_t(cell>>16));
        Point p{};
        Call(0x83ab50,{0,0,0,0,P(&p)},{cell});
        Value(Bits(p.x));Value(Bits(p.y));Value(Bits(p.z));
    }
};
} // namespace platStats
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    porder::Prepare();
    int result=platStats::Cases<platStats::Original>(argc,argv);
    porder::Finish();
    return result;
}
