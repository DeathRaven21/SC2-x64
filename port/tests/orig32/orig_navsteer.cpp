#include "navigation_agent.h"
#include "../navsteer_fixture.h"

namespace navsteer {
struct Original : nav32::Agent {
    nav32::Grid grid;
    nav32::Route route[2];
    explicit Original(const Data& d):grid(width,height,d.cost,Pack(d.origin)) {
        using nav32::Byte;
        Set(0,d.id);
        for (U k=0;k<2;++k) {
            for(U j=0;j<1+d.id%10;++j) route[k].Add(d.id+j+(k&&d.turn),Pack(d.p));
            Set(0x78+4*k,P(route[k].owner));
        }
        params[4]=Bits(d.max);params[6]=Bits(d.brake);params[9]=Bits(d.rate);
        Byte(desc+0x28)=d.turn;
        Set(12,Bits(d.x));Set(16,Bits(d.z));Set(20,Bits(4.5f));
        Set(0x19,Pack(d.p));Set(0x1d,Pack(d.a));
        Set(0x28,3);Set(0x2c,Bits(.8f));Set(0x30,Bits(-.6f));Set(0x34,Bits(d.heading));
        Set(0x3c,Bits(d.speed));Flag(0x21)=d.flags21;Flag(0x40)=d.flags40;
        Flag(0x54)=d.flags54;Flag(0xa0)=d.flagsA0;Flag(0x55)=8;Flag(0x80)=7;
        Set(0x60,Bits(d.goal[0]));Set(0x64,Bits(d.goal[1]));Set(0x6c,Bits(d.radius));
        Set(0x90,Bits(3.f));Set(0x94,Bits(-1.25f));Set(0xe8,Bits(86.f));Set(0xec,Bits(2.f));
        Set(0xac,d.grid?P(grid.owner):0);
        Set(0x44,d.hasGroup?P(handle):0);Set(0x48,1);
        group[1]=d.leader?P(leader):0;Byte(P(leader)+0x54)=1;
        Byte(g+10)=d.groupFlags;Byte(g+0x4c)=d.placement;
        group[0x34/4]=Bits(-d.heading);
        slots[1][9]=Bits(d.x);slots[1][10]=Bits(d.z);Byte(P(slots+1)+0x35)=d.useSlot;
    }
    void Snapshot() {
        for(U off:{0x0c,0x10,0x19,0x1d,0x28,0x2c,0x30,0x34,0x38,0x3c,0x50,0x58,0x5c,
                   0x60,0x64,0x68,0x6c,0x70,0x90,0x94,0xdc,0xe8,0xec})
            Log(Get(off));
        for(U off:{0x18,0x4d,0x55,0x56,0x80}) Log(Flag(off));
        for (U k=0;k<2;++k) {Log(Get(0x78+4*k)!=0);Log(route[k].Size());}
    }
    void Displace(const Data& d,U mask) {
        for (U k=0;k<2;++k) if (!(mask&(1u<<k))) Set(0x78+4*k,0);
        auto center=Point((d.low.x+d.high.x)/2,(d.low.z+d.high.z)/2);
        Call(0xb37600,{a},{Pack(center),Pack(d.low),Pack(d.high)});
        Snapshot();
        Log(Get(0x14));
        for (auto& r:route) Log(r.path[0x18/4]&255);
    }
    void Limit(const Data& d) {
        float v[]{d.x,d.z};
        Log(Call(0xb36b90,{P(v)},{Bits(d.radius)})&255);Put(v[0]);Put(v[1]);
    }
    void SetGoal(const Data& d) { Call(0xb363d0,{P(d.goal),0,0,0,0,a});Snapshot(); }
    void Finish() { Call(0xb36a10,{a});Snapshot(); }
    void CheckDistance() { Call(0xb37510,{a});Snapshot(); }
    void Stop(bool success,bool abort) {
        Call(0xb36a40,{0,0,0,0,a},{U(success),U(abort)});Snapshot();
    }
};
} // namespace navsteer
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    nav32::Redirect();
    return navsteer::Run<navsteer::Original>(argc,argv);
}
