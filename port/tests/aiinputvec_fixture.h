#pragma once
#include "float_fixture.h"
#include "../include/gpg/Geometry.h"

namespace inputvec {
using V=gpg::Vector3;
using U=std::uint32_t;
inline void Check(bool ok) { if (!ok) std::abort(); }
inline void Dump(const V* points,U size,U cap,U pos) {
    std::printf("%u/%u/%u ",size,cap,pos);
    for (U i=0;i<size;++i) floats::Print(points[i]);
    std::putchar('\n');
}

template<class Driver>
int Run(int count) {
    floats::Random random{0x691710};
    const auto scalar=[&] {
        U bits=random.Next();
        if (!(bits&3)) bits|=0x7f800001u;
        return floats::FromBits(bits);
    };
    for (U i=0;i<U(count);++i) {
        V values[20];
        for (auto& v:values) v={scalar(),scalar(),scalar()};
        values[0].x=floats::FromBits(0x7f800023);
        values[1].y=floats::FromBits(0xff8000aa);
        const auto old=i%19;
        const auto pos=(i%3==0) ? old : random.Next()%(old+1);
        const auto n=i%2==0 ? 1u : random.Next()%10;
        const auto cap=i%4==0 ? old : i%4==1 ? old+n : old+random.Next()%8;
        const auto source=old && (i&2) ? random.Next()%old : old;
        Driver::Insert(values,old,cap,pos,n,source);
    }
    Driver::Finish();
    return 0;
}
} // namespace inputvec
