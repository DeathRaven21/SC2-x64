#pragma once
#include "nav_route.h"
#include "../navformation_fixture.h"
namespace navformation {
using namespace nav32;
struct Original {
    Agent agents[maxMembers];
    Route route;
    U group[0xb0/4]{},g=P(group),handle[3]{g,100,100};
    U slots[maxMembers+1][16]{};
    DirectionGrid grid;
    explicit Original(const Case& d) : grid(width,height,d.cells,0) {
        Byte(g+10)=d.flags;Byte(g+0x4c)=d.placement;
        Write(g+0x30,Bits(-2));Write(g+0x34,Bits(d.heading));Write(g+0x3c,Pack(d.goal));
        Write(g+0x40,Bits(d.reach));Byte(g+0x4d)=d.delay;Write(g+0x76,d.count);
        Write(g+0x84,P(slots));Write(g+0x88,P(slots+d.count+1));Write(g+12,P(route.owner));
        if (d.leader) Write(g+4,agents[d.leader-1].a);
        slots[0][14]=1;slots[0][15]=d.count;
        for (U i=0;i<d.count;++i) {
            auto& a=agents[i];auto& b=d.agents[i];
            a.Set(0x44,P(handle));a.Set(0,i+1);a.Set(0x48,i+1);
            a.Set(12,Bits(b.x));a.Set(16,Bits(b.z));a.Set(0x19,Pack(b.cell));a.Set(0x68,Pack(b.goal));
            a.Flag(0x54)=b.flags&1;a.Flag(0x40)=(b.flags>>1)&3;a.Flag(0xa8)=(b.flags>>3)&1;
            a.Set(0x28,b.mode);a.Set(0x6c,Bits(b.radius));a.Set(0x34,Bits(b.heading));
            a.Set(0xc2,b.flags&16?0xffff:3);
            a.params[4]=Bits(b.speed);a.Flag(0x4d)=(b.flags>>5)&1;
            a.Flag(0x21)=(b.flags>>6)&1;a.params[6]=Bits((b.flags>>7)&1);
            a.Set(0x3c,Bits(2.5f));a.Flag(0x80)=3;a.Set(0x90,Bits(3));a.Set(0x94,Bits(4));
            auto& p=slots[i+1];p[0]=a.a;p[9]=Bits(b.gx);p[10]=Bits(b.gz);
            p[11]=Bits(3);p[12]=Bits(1);p[13]=0x709;p[5]=Bits(b.offset);
            p[14]=(i+1==d.count)?0:i+2;p[15]=i;
        }
    }
    void Select(const Case& d) {
        Byte(g+9)=d.center;Write(g+0x68,Bits(d.heading));
        Write(g+0x50,Bits(1.5f));Write(g+0x64,Bits(4));
        U r=P(route.path);
        Write(r+0x6c,P(grid.owner));Byte(r+0x18)=d.routeFlags;Byte(r+0x1d)=d.skip;
        Write(r+1,~0u);Write(r+5,Pack({11,17}));
        for (U i=0;i<d.count;++i) {
            auto flags=d.agents[i].flags;
            slots[i+1][2]=1+(flags>>9)%7;
            if (flags&256) {
                agents[i].Set(0x78,P(route.owner));
                Call(0xb4ad00,{0,0,0,0,0,r},{i+1,agents[i].Get(0x19),(flags>>12)%4});
            }
        }
        Out(Call(0xb3de40,{},{g})&255);
        Out(Read(g+0x64));Out(Read(g+0x68));Out(Read(g+0x38));
        Out(Read(g+0x3c));Out(Read(g+0x1c));Out(Read(g+0x58));Out(Byte(g+0x54));
    }
    void Probe(const Case& d) {
        if (d.choose) return Select(d);
        Out(Call(0xb3da20,{g})&255);Out(Call(0xb3d780,{0,0,g,0,group[1]}));
        Call(0xb3dc50,{},{g});
        if (d.op==0) Call(0xb3da60,{0,0,g});
        if (d.op==1) Call(0xb3d700,{0,g});
        else if (d.op==2) Call(0xb3d720,{0,g},{1});
        else Out(Call(0xb3dae0,{0,0,0,0,g})&255);
    }
    void Report(const Case& d) {
        Out(Byte(g+10));Out(Byte(g+0x4c));Out(Read(g+0x30));
        Out(group[1]?Read(group[1]):0);Out(Byte(g+0x4d));Out(Read(g+0x40));
        Out(Read(g+0x76)&0xffff);Out(group[3]!=0);Out(Call(0xb3da20,{g})&255);
        for (U i=0;i<d.count;++i) {
            auto& a=agents[i];auto& p=slots[i+1];
            Out(a.Flag(0x40));Out(a.Get(0x28));Out(a.Get(0x38));
            Out(a.Get(0x58));Out(a.Get(0x5c));Out(a.Get(0x3c));Out(a.Flag(0x80));Out(a.Get(0x90));
            Out(p[11]);Out(p[12]);Out(Byte(P(p)+0x34));Out(Byte(P(p)+0x35));
        }
    }
};
} // namespace navformation
