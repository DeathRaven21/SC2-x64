#pragma once
#include <cstdint>
#include <cstdlib>
#include <cstdio>
#include <cstring>
#include <limits>

namespace unitnav {
using U=unsigned;
using B=unsigned char;
inline U Bits(float v) { U b;std::memcpy(&b,&v,4);return b; }
inline U Pack(int x,int z) { return std::uint16_t(x)|(U(z)<<16); }
inline void Show(U value) { std::printf(" %x",value); }
struct Input {
    static constexpr U width=16,height=15;
    // During an edge correction the original uses the old coordinates
    // as a flat offset. Keep those reads inside initialized test storage.
    B cells[width*32]{};
    U grids,kind,category,size,movement,start;
    bool water,wet,alternate,agent;
    U from,to;
    float radius;
    B footprint,alt,sizeX;
    explicit Input(U i) {
        U seed=i^0xd14c;
        auto next=[&]() { return (seed=1664525*seed+1013904223)>>8; };
        grids=next()%7;
        kind=next()%4;
        size=next()%5;
        category=i%3 ? 0 : next()%5;
        movement=i%13;
        water=bool(next()&1) && grids>=3;
        wet=bool(next()%4==0);
        agent=i%11!=7;
        alternate=bool(next()&1);
        start=next()%7;
        const float values[]{-1,-1,-1,0,.1f,1.5f,1.50001f,2,2.5f,2.51f,3.2f,
                             std::numeric_limits<float>::quiet_NaN()};
        radius=values[next()%12];
        footprint=next()%13;
        alt=next()%9;
        sizeX=i%4 ? 0 : B(next()%7);
        from=Pack(int(next()%35)-8,int(next()%36)-8);
        to=Pack(next()%width,next()%height);
        for(U i=0;i<width*height;++i) {
            auto& cell=cells[i];
            U v=next()%4;
            cell=v==3?255:B(v);
        }
    }
};
struct Placement {
    U layer,army,priority;
    bool flying,pushable,soft,rotate,ignore,killed,disableOnKilled;
    float pose[7],speed,turn,airSpeed,airTurn,accel,brake,force,range,friction;
    // Motion velocity survives serialization. Registration creates a
    // separate navigator, even for a unit already moving at load time.
    float velocity[6]{1,2,3,4,5,6};
    explicit Placement(U n) {
        if (n%8==0 || n%8==2) {
            bool engineer=n%8==0;
            velocity[0]=velocity[3]=engineer?.212132f:-.118189f;
            velocity[1]=velocity[4]=0;
            velocity[2]=velocity[5]=engineer?.212132f:-.382140f;
        }
        U seed=n+5389;
        auto next=[&]() { return (seed=1664525*seed+1013904223)>>8; };
        const U layers[]={0,1,2,4,8,16,19};
        layer=layers[n%7];army=next()%41;priority=next()%512;
        flying=n&1;pushable=n&2;soft=n&4;rotate=n&8;ignore=n&16;
        killed=n&32;disableOnKilled=n&64;
        for (U i=0;i<4;++i) pose[i]=float(int(next()%1001)-500)/521.f;
        pose[4]=float(int(next()%91)-10)*.25f;pose[5]=4;pose[6]=float(int(next()%135)-25)*.25f;
        speed=float(next()%40)/3;turn=float(next()%361);
        airSpeed=float(next()%75)/3;airTurn=float(next()%25)/7;
        accel=float(next()%30)/7;brake=float(next()%20)/3;
        force=float(int(next()%12)-4)*.5f;range=float(int(next()%17)-7)*.25f;
        friction=float(next()%21)*.1f;
    }
};
template<class T> int Run(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):4096;
    for(U i=0;i<n;++i) {
        Input d(i);
        T t(d);
        std::printf("%u",i);
        t.Map(d);
        t.Change(d.movement);
        t.Change(8);
        t.Change(6);
        t.Spawn(d,Placement(i));
        std::puts("");
    }
    return 0;
}
} // namespace unitnav
