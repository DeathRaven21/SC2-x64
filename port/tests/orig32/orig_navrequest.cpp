#include "nav_route.h"
#include "../navrequest_fixture.h"

namespace navrequest {
using namespace nav32;
struct Original : Agent {
    Grid costs,regions,local;
    DirectionGrid dirs;
    Route route;
    U r=P(route.path),ref=P(route.owner),start;
    explicit Original(const Case& d):costs(width,height,d.cost,Pack(d.origin)),
        regions(width,height,d.regions,Pack(d.origin)),local(9,9,d.cost,Pack(d.origin)),
        dirs(width,height,d.directions,Pack(d.origin)),start(Pack(d.b)) {
        route.owner[2]=100;
        Set(0,d.id);
        Set(0x19,Pack(d.p));Set(0x68,Pack(d.p));Flag(0x21)=d.flags21;Flag(0x40)=d.flags40;
        Flag(0x4d)=7;Flag(0x74)=11;
        if (d.first) Set(0x78,ref);
        if (d.second) Set(0x7c,ref);
        if (d.hasGroup) Set(0x44,P(handle));
        Byte(g+10)=d.groupFlags;group[0x88/4]=P(slots+1);
        if (d.groupRoute) Write(g+12,ref);
        Byte(r)=2;Byte(r+9)=d.region;
        Write(r+1,Pack(d.p));Write(r+5,Pack(d.p));Write(r+12,Bits(d.x));Write(r+16,Bits(d.z));
        Byte(r+0x18)=d.routeFlags;Byte(r+0x1d)=d.renew;Byte(r+0x28)=7;
        Write(r+0x60,P(costs.owner));Write(r+0x64,d.shortGrid?P(local.owner):P(costs.owner));
        if (d.useRegions) Write(r+0x5c,P(regions.owner));
        Write(r+0x68,P(dirs.owner));
        if (d.direct) Write(r+0x6c,P(dirs.owner));
        if (d.preload) {
            route.Add(d.id,Pack(d.high));
            route.Add(d.id+1,Pack(d.low));
            route.Add(d.id-7,Pack(d.a));
        }
    }
    void Init(const Case& d) {
        U x=0;
        Call(0x65f940,{g,0,0,0,P(&x)});
        Log(x==ref);Call(0x663e70,{0,0,0,0,P(&x)});Log(!x);
        Log(Call(0xb4a920,{P(d.target)},{r,P(&start),U(d.adjust)})&255);Log(start);
    }
    void Reuse(const Case& d) { Log(Call(0xb36840,{},{a,d.type,P(d.goal)})&255); }
    void Recheck(const Case& d) {
        Log(Call(0xb4ab80,{P(d.goal),0,0,0,r},{P(&start)})&255);Log(start);
        Log(Call(0xb4ac00,{0,r})&255);
    }
    void Apply(const Case& d) {
        Log(Call(0xb4b390,{r},{Pack(d.a)})&255);
        Log(Call(0xb365c0,{},{a,ref})&255);
    }
    void Delay(const Case& d) {
        if (d.far) {
            if (route.Size()) Write(r+0x38,Pack({1850,320}));
            else Write(r+5,Pack({850,160}));
        }
        Call(0xb4b450,{0,0,0,0,r},{d.extra});
        Log(Read(r+0x20));Log(Read(r+0x24));
    }
    void Snapshot(const Case& d) {
        Log(Get(0x19));Log(Get(0x28));Log(Flag(0x4d));Log(Get(0x60));Log(Get(0x64));Log(Get(0x68));
        Log(Get(0x70));Log(Flag(0x74));Log(Get(0x78)==ref);Log(Get(0x7c)==ref);
        Log(Read(g+12)==ref);Log(Byte(g+10));
        Log(Byte(r+9));Log(Byte(r+0x18));Log(Byte(r+0x1c));Log(Byte(r+0x1d));Log(Byte(r+0x28));
        Log(Read(r+0x64)==P(costs.owner));Log(route.Size());
        for (U offset:{1,5,12,16,0x34,0x38,0x3c,0x40}) Log(Read(r+offset));
        for (U id:{d.id,d.id+1,d.id+2}) {
            U cell=0;Call(0xb4b560,{P(&cell),0,0,0,r,id});Log(cell);
        }
    }
};
} // namespace navrequest
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    nav32::Redirect();
    return navrequest::Run<navrequest::Original>(argc,argv);
}
