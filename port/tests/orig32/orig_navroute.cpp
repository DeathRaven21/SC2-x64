#include "nav_route.h"
#include "navadvance_driver.h"
#include "../navroute_fixture.h"
namespace navroute {
using namespace nav32;
U response;
U __fastcall Request(U type,U,U goal,U cell,U scale) {
    Log(type&255);Log(cell);Log(Read(goal));Log(Read(goal+4));Log(scale);
    return P(&response);
}
struct Original : navadvance::Original {
    Grid costs;
    DirectionGrid dirs;
    U field[0x60/4]{},ptr=P(field);
    U flags=0,planner=P(&flags);
    Route routes[3];
    explicit Original(const Case& d):navadvance::Original(d),costs(width,height,d.cost),
        dirs(width,height,d.dirs,0) {
        flags=d.priority ? 2:0;
        response=d.request?P(routes[2].owner):0;
        std::memcpy(field+0x34/4,&costs,12);
        field[0x40/4]=P(d.packed);
        Set(0,d.id);
        for(U k=0;k<3;++k) {
            auto p=P(routes[k].path);
            Byte(p)=7;
            Byte(p+0x18)=d.routeFlags;
            Byte(p+0x1d)=d.renew;
            Write(p+0x78,P(&planner));
            Write(p+12,Bits(d.rx));Write(p+16,Bits(d.rz));
            Write(p+5,k==2 ? Pack(d.high):Pack(d.low));
            Write(p+1,k==2 ? Pack(d.low):Pack(d.high));
            Write(p+0x34,Read(p+5));Write(p+0x38,Read(p+5));
            Write(p+0x68,P(dirs.owner));
            if (d.field) Write(p+0x30,P(&ptr));
            Write(p+0x64,P(costs.owner));
            if (d.Directions(k)) Write(p+0x6c,P(dirs.owner));
            if (k!=2 && d.add) {
                routes[k].Add(d.id,Pack(d.high));
                Write(routes[k].head[3]+8,(Read(routes[k].head[3]+8)&0xffff0000u)|1234u);
            }
        }
        if (d.First()) Set(0x78,P(routes[0].owner));
        if (d.Second()) Set(0x7c,P(routes[1].owner));
        Flag(0x18)=d.position;Set(0x68,Pack(d.targetCell));
        Set(0x70,Bits(d.other?500.f:80.f));Flag(0x74)=d.old;
        Flag(0x56)=d.other?16:d.mask;
    }
    void Setup(const Case& d) {
        Log(CallSSE(0xb47190,{0,0,0,0,0,0,Bits(d.max),Bits(d.brake)}));
        // Release a final owning handle while a weak observer remains.
        U slot=Call(0xefe00e,{},{4});
        Write(slot,0);
        U owner[]{slot,1,1};
        U holder=P(owner);
        Call(0xb37bf0,{0,0,0,0,P(&holder)});
        Log(!holder);Log(owner[0]==0 && owner[1]==0 && owner[2]==1);
        U p=0;
        Log(Call(0xb56cf0,{},{P(&dirs),P(&p),Pack(d.cell)})&255);Log(p);
        auto r=P(routes[2].path);
        Log(Call(0xb4ad90,{r},{d.id+3,Pack(d.cell),U(d.other)})&255);
        for(U cell:{Pack(d.low),Pack(d.high),Pack(d.high)})
            Log(Call(0xb4ae80,{r},{d.id+5,cell})&255);
    }
    void After(const Case& d) {
        Log(Flag(0x74));Log(Get(0x60));Log(Get(0x64));Log(Get(0x68));
        for(U off:{0x78,0x7c}) {
            unsigned value=0;
            for(U k=0;k<3;++k) if (Get(off)==P(routes[k].owner)) value=k+1;
            Log(value);
        }
        Log(Byte(ptr+0x58));
        for (auto& route:routes) {
            auto p=P(route.path);
            Log(Byte(p+0x18));Log(Byte(p+0x1a));Log(route.Size());
            for(U offset:{0x34,0x38,0x3c,0x40}) Log(Read(p+offset));
            for (U key:{d.id,d.id+3,d.id+5}) {
                U e=route.head[4];
                while (e!=P(route.head)) {
                    if (Read(e)==key) {Log(Read(e+4));Log(Read(e+8)&0xffff);break;}
                    e=Read(e+(key<Read(e)?12:20));
                }
            }
        }
    }
};
} // namespace navroute
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    nav32::Redirect();
    HookJump(0xb4dcd0,reinterpret_cast<void*>(&navroute::Request));
    return navroute::Run<navroute::Original>(argc,argv);
}
