#pragma once
#include "float_fixture.h"
#include "../include/gpg/Geometry.h"
#include "../include/gpg/Rect.h"
#include <climits>
#include <cstdint>

namespace spatial {
using Box=gpg::AxisAlignedBox;
using Point=gpg::Vector3;
constexpr unsigned Entries=32;
static unsigned step,boundsCalls;
static Box bound;
static Box Bounds() { ++boundsCalls;return bound; }
static void Check(bool ok) {
    if (!ok) { std::fprintf(stderr,"spatial %u\n",step);std::abort(); }
}
static void AreaTrace(Area a) { std::printf("%x,%x,%x,%x ",a.x,a.y,a.width,a.height); }
static void Parameters(unsigned w,unsigned h,unsigned mask,unsigned shift) {
    std::printf("G%u,%u,%x,%u ",w,h,mask,shift);
}
static void Storage(unsigned blocks,unsigned free) {
    std::printf("B%u,%u,%u ",blocks,free,boundsCalls);
}
static void Begin(unsigned w,unsigned h);
static void End();
static void Add(unsigned i,unsigned flags);
static void Remove(unsigned i);
static void State();
static Area Convert(gpg::Rect2i);
static Area Convert(gpg::Rect2f);
static Area Convert(const Box&);
static Area Update(unsigned index,int mode,const Box& box);
static void Rectangle(Area,unsigned mask);
static void Line(Point from,Point to,unsigned mask);
static void Result();
static void Insert();
static int Run(unsigned count) {
    floats::Random rng{0xaef7237u};
    const unsigned flags[]={0x100,0x200,0x400,0x800,0x300,0xc00,0x401,1,0xf00,0x802,0x600};
    const unsigned masks[]={0xf00,0x100,0x200,0x400,0x800,0x300,0xc00,0x801,0x402,0,0x7ff};
    const auto fraction=[&] { return (int(rng.Next()%1024)-256)*0.125f; };
    const auto many=[&] {
        switch (rng.Next()%6) {
        case 0:return floats::FromBits(rng.Next());
        case 1:return float(rng.Next()%524288)-26.f;
        default:return fraction();
        }
    };
    const int extremes[]={INT_MIN,-9,-4,-1,0,1,3,4,8,65535,262139,262140,262141,INT_MAX};
    for (;step<count;++step) {
        if (step%128==0) {
            const int pattern=step/128%3;
            Begin(pattern==0?128:pattern==1?77:256,pattern==0?64:pattern==1?45:128);
            for (unsigned i=0;i<Entries;++i) {
                Add(i,flags[i%11]);
                Box box{{3.9f,55,3.6f},{14.1f,57,16.5f}};
                if (!i && step%384==0) box={{0,1,0},{512,8,512}};
                AreaTrace(Update(i,i%2,box));
            }
            Insert();
            State();
            Rectangle({0,0,2,2},0xf00);Result();
            Line({4,1,4},{4,1,4},0xf00);Result();
        }
        const int a=extremes[step%14],b=extremes[rng.Next()%14];
        AreaTrace(Convert(gpg::Rect2i{a,b,int(rng.Next()),extremes[rng.Next()%14]}));
        AreaTrace(Convert(gpg::Rect2f{many(),many(),many(),many()}));
        AreaTrace(Convert(Box{{many(),0,many()},{many(),0,many()}}));
        unsigned index=rng.Next()%Entries;
        auto x=fraction(),y=fraction();
        Box box{{x,many(),y},{x+fraction(),many(),y+fraction()}};
        int mode=int(rng.Next()%3);
        AreaTrace(Update(index,mode,box));
        if (step%7==0) AreaTrace(Update(index,mode,box));
        State();
        unsigned filter=masks[step%11];
        Area query=Convert(gpg::Rect2f{fraction(),fraction(),fraction(),fraction()});
        if (step%5==0) query={0,0,65535,65535};
        if (step%13==0) query={65535,65535,1,1};
        Rectangle(query,filter);
        Result();
        Point from{fraction(),many(),fraction()},to{fraction(),many(),fraction()};
        switch (step%9) {
        case 0:to=from;break;
        case 1:to.x=from.x;break;
        case 2:to.z=from.z;break;
        case 3:from={-32.f,0,-8.f};to={32.f,0,56.f};break;
        case 4:from={48.f,0,48.f};to={0,0,0};break;
        }
        Line(from,to,filter);
        Result();
        if (step%128==127 || step+1==count) {
            for (unsigned i=0;i<Entries;++i) Remove((i*5)%Entries);
            Rectangle({0,0,65535,65535},0xf00);Result();
            State();
            End();
        }
        std::puts("");
    }
    return 0;
}
} // namespace spatial
