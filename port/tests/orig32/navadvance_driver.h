#pragma once
#include "navigation_agent.h"
#include "../navadvance_fixture.h"

namespace navadvance {
struct Original : nav32::Agent {
    explicit Original(const Frame& d) {
        using nav32::Byte;
        params[0]=Bits(d.body);params[4]=Bits(d.max);params[5]=Bits(d.accel);
        params[6]=Bits(d.brake);params[9]=Bits(d.rate);
        Set(12,Bits(d.x));Set(16,Bits(d.z));Set(20,Bits(4.5f));
        Set(0x19,Pack(d.p));Set(0x24,Bits(d.turnDelta));
        Set(0x28,d.state);Set(0x2c,Bits(-.6f));Set(0x30,Bits(.8f));
        Set(0x34,Bits(d.heading));Set(0x38,Bits(d.target));Set(0x3c,Bits(d.speed));
        Flag(0x21)=d.flags21;Flag(0x40)=d.flags40;Flag(0x54)=d.flags54;
        Flag(0xa8)=d.groupSkip;Flag(0x55)=d.through;Flag(0x80)=7;
        Set(0x60,Bits(d.goal[0]));Set(0x64,Bits(d.goal[1]));Set(0x6c,Bits(d.radius));
        Set(0x90,Bits(d.vx));Set(0x94,Bits(d.vz));Set(0xe8,Bits(d.px));Set(0xec,Bits(d.pz));
        Set(0xdc,Bits(d.multiplier));Set(0x58,Bits(d.fx));Set(0x5c,Bits(d.fz));Set(0x50,Bits(d.turnDistance));
        Flag(0xd8)=d.pushFlag;Set(0xf0,d.contacts);
        Set(0x88,Bits(d.initial));Set(0x8c,Bits(d.delta));Flag(0x4d)=d.direct;
        Set(0x44,d.hasGroup?P(handle):0);Set(0x48,1);
        Byte(g+0x4c)=d.placement;group[0x34/4]=Bits(-d.heading);
        slots[1][0]=a;Byte(P(slots+1)+0x35)=d.useSlot;
        slots[1][7]=Bits(d.x-2.f);slots[1][8]=Bits(d.z+1.f);
        slots[1][9]=Bits(d.x+d.delta);slots[1][10]=Bits(d.z-d.initial);
        slots[1][11]=Bits(d.scale);
    }
    void Point(const Frame& d) {
        for (U fn:{0xb46800u,0xb468c0u}) {
            float v[]{d.vx,d.vz};
            Call(fn,{P(d.goal),0,0,0,P(v),a});
            Put(v[0]);Put(v[1]);
        }
    }
    void Advance(const Frame& d) {
        Log(Call(0xb36bf0,{a},{Bits(d.dt)})&255);
        for (U off:{0x28,0x24,0x2c,0x30,0x34,0x38,0x3c,0x58,0x5c,0x70,
                   0x88,0x8c,0x90,0x94,0xdc,0xe8,0xec}) Log(Get(off));
        for (U off:{0x55,0x56,0x80,0xd8}) Log(Flag(off));
    }
};
} // namespace navadvance
