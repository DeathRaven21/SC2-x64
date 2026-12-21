#pragma once
#include "simbeat_original.h"
#include "navwave_driver.h"
#include "../simnav_fixture.h"
#include <cstdarg>

namespace simnav {
using nav32::Read;
using nav32::Write;
using nav32::Byte;
static int __cdecl Format(char* dst,std::size_t n,const char* fmt,va_list args) {
    return _vsnprintf(dst,n,fmt,args);
}
struct Original {
    simbeat::Original game;
    U nav=0,paths=0,agents[3]{};
    explicit Original(const simbeat::Trial& t,const Map& map) : game(t) {
        Call(0xb428a0,{0,0,0,0,P(&nav)});
        Call(0xb4dae0,{0,0,0,0,P(&paths)});
        Write(game.sim+0x930,P(&nav));Write(game.sim+0x92c,P(&paths));
        auto cost=Read(Call(0xb4dbb0,{h,w},{P(&paths),0}));
        std::memcpy(reinterpret_cast<void*>(Read(Read(cost)+12)),map.costs,sizeof(map.costs));
        Call(0xb4db90,{P(&paths)});
        float dir[]{1,0};
        for (U j=0;j<map.count;++j) {
            auto p=map.start[j];
            auto a=agents[j]=Call(0xb42950,{P(&nav)},{Bits(p.x+.5f),Bits(p.z+.5f),P(dir)});
            Write(cost+4,Read(cost+4)+1);Write(a+0xac,cost);
            Byte(Read(a+8)+0x28)=0;
            Call(0xb429a0,{P(&nav),0,0,0,a},{1});
        }
    }
    ~Original() {
        Call(0xb42900,{0,0,0,0,0,P(&nav)});
        Call(0xb4db50,{0,0,0,0,0,P(&paths)});
    }
    void Issue(U j,Cell goal,U radius) {
        float dst[]{goal.x+.5f,goal.z+.5f};
        U a=agents[j];
        U owner=Read(Call(0xb4dcd0,{P(&paths),0},{P(dst),Read(a+0x19),Bits(float(radius))}));
        Check(owner!=0);
        Write(owner+4,Read(owner+4)+1);
        Check(Call(0xb365c0,{},{a,owner})&255);
    }
    void Advance(U delta) { game.Advance(delta); }
    void Position(U j) {
        U a=agents[j];
        Show(Read(a+12));Show(Read(a+16));Show(Read(a+0x19));Show(Byte(a+0x18)&3);
        for (U o:{0x28,0x2c,0x30,0x34,0x3c,0x58,0x5c,0x70}) Show(Read(a+o));
        Show(Byte(a+0x74)&1);
        for (U off:{0x78,0x7c}) {
            U r=Read(a+off);
            if (r) r=Read(Read(Read(r)));
            Show(r?Byte(r+0x18):0);Show(r && Read(r+0x6c));
        }
    }
};
} // namespace simnav
