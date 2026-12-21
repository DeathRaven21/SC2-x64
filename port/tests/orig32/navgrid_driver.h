#pragma once
#include "../navgrid_fixture.h"
#include "navformation_driver.h"

namespace navformation {
struct GridOriginal : Original {
    Grid cost;
    explicit GridOriginal(const GridCase& d) : Original(d),cost(width,height,d.costs) {
        Write(g+0x10,P(cost.owner));Write(g+0x3c,Pack(d.finish));
        Write(g+0x48,Bits(d.marks%690));Byte(g+0x2c)=d.limit;
        Write(g+0x68,Bits(d.offset));Write(g+0x78,d.initial);
        Write(g+0x64,Bits(4));Byte(g+0x60)=d.marks&3;
        Write(g+0x14,Bits(d.start.x+.25f));Write(g+0x18,Bits(d.start.z+.75f));Write(g+0x1c,Pack(d.start));
        Write(g+0x24,Bits(d.start.x+d.ahead));Write(g+0x28,Bits(d.start.z-d.ahead));
        Write(g+0x30,Bits(d.speed));Write(g+0x50,Bits(1.5f));
        auto r=P(route.path);
        Write(r+0x6c,(d.routing&1)?P(grid.owner):0);
        Write(r+0x64,P(cost.owner));Write(r+5,Pack(d.finish));
        for (U i=0;i<d.count;++i) {
            auto& t=slots[i+1];auto& a=agents[i];auto flags=d.agents[i].flags;
            t[1]=i+1;t[2]=1+(flags>>9)%6;
            t[13]=((flags>>12)&7)*256+(flags%4==1?d.initial:0);
            a.params[0]=Bits(t[2]*.5f);a.Set(0xac,(flags&256)?P(cost.owner):0);
            a.Set(0x70,Bits(flags%500));
            if (flags&512) a.Set(0x78,P(route.owner));
            a.Set(0x2c,Bits(d.agents[i].offset));a.Set(0x30,Bits(1));
        }
        Call(0xb382a0,{},{g});
        Write(g+0x5c,Bits(d.extent*d.extent));
        if (d.marks&4) Byte(g+10)&=~4;
    }
    void Step(const GridCase& d,U j) {
        if (j==5 && (d.routing&4)) Byte(g+0x4c)|=1;
        Call(0xb3f270,{g});
    }
    void Snapshot(const GridCase& d) {
        Out(Byte(g+10));Out(Byte(g+0x75));Out(Read(g+0x76)&0xffff);Out(Read(g+0x78)&0xffff);Out(Read(g+0x68));
        for (U i=0;i<d.count;++i) {
            auto& t=slots[i+1];
            Out(Read(t[0]));Out(agents[i].Get(0x48));Out(t[13]>>8&255);
            Out(t[13]&255);Out(t[11]);Out(t[12]);
            Out(t[9]);Out(t[10]);Out(t[7]);Out(t[8]);
        }
    }
};
} // namespace navformation
