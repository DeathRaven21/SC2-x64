#include "nav_route.h"
#include "../navgroup_fixture.h"
namespace navgroup {
using namespace nav32;
struct Original : Agent {
    Grid costs;
    DirectionGrid directions;
    Route route;
    U r=P(route.path);
    explicit Original(const Case& d) : costs(width,height,d.cost,Pack(d.origin)),
        directions(width,height,d.cost,Pack(d.origin)) {
        Byte(g+10)=d.groupFlags;Byte(g+0x4c)=d.placement;
        group[1]=d.leader ? a:0;
        group[7]=Pack(d.a);group[5]=Bits(d.x+.75f);group[6]=Bits(d.z-.5f);
        group[0x34/4]=Bits(d.heading);
        Byte(g+0x60)=7;Byte(g+0x6c)=56;
        Write(g+0x78,0xce31);Write(g+0x6d,Pack({-1,-2}));Write(g+0x71,Pack({3,4}));
        group[0x40/4]=Bits(1);group[0x3c/4]=~0u;
        group[0x88/4]=P(slots+(d.empty ? 1:2));
        if (!d.empty) {
            slots[0][14]=1;slots[1][0]=a;slots[1][11]=Bits(d.brake);
            Byte(P(slots+1)+0x35)=7;Byte(P(slots+1)+0x34)=2;
        }
        Flag(0x21)=d.flags21;Flag(0x54)=d.flags54;Flag(0x40)=5;
        params[4]=Bits(d.max);params[9]=Bits(d.rate);Set(0x6c,Bits(d.radius));
        Set(12,Bits(d.x));Set(16,Bits(d.z));Set(0x19,Pack(d.p));Set(0x1d,Pack(d.b));Set(0x68,Pack(d.low));
        Set(0xac,d.grid?P(costs.owner):0);
        Write(r+5,Pack(d.goalCell));Write(r+1,Pack(d.repeat ? d.high:d.goalCell));
        Write(r+0x6c,d.routeGrid?P(directions.owner):0);Write(r+0x64,d.show?P(costs.owner):0);
        Set(0x78,d.route?P(route.owner):0);
    }
    void Slots(bool b) { Call(0xb3d4b0,{0,g},{U(b)}); }
    void Reset() { Call(0xb3cfa0,{0,0,0,0,g}); }
    using Agent::Set;
    void Set(bool use) { Log(Call(0xb3d0e0,{},{g,use ? P(route.owner):0})&255); }
    void Activate() { Call(0xb3ceb0,{g}); }
    void ActivateRoute() { U ptr=P(route.owner);Call(0xb3ce50,{0,0,0,0,g},{P(&ptr)}); }
    void Clear() { Call(0xb3cf50,{0,0,0,0,g}); }
    void Snapshot() {
        Log(group[1]==a);Log(Byte(g+10));Log(Byte(g+0x4c));
        Log(group[3]==P(route.owner));Log(group[4]==P(costs.owner));Log(Flag(0x40));
        for(U off:{0x14,0x18,0x1c,0x20}) Log(Read(g+off));
        Log(Byte(g+0x2c));
        for(U off:{0x34,0x38,0x3c,0x40,0x48}) Log(Read(g+off));
        Log(Byte(g+0x4d));Log(Byte(g+0x60));Log(Byte(g+0x6c));
        Log(Read(g+0x6d));Log(Read(g+0x71));Log(Byte(g+0x75));
        Log(Read(g+0x76)&0xffff);Log(Read(g+0x78)&0xffff);
        if(slots[0][14]) {
            Log(slots[1][11]);Log(Byte(P(slots+1)+0x34));Log(Byte(P(slots+1)+0x35));
        }
    }
};
} // namespace navgroup
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    nav32::Redirect();
    return navgroup::Run<navgroup::Original>(argc,argv);
}
