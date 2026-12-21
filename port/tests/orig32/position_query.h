#pragma once
#include "bvser.h"
#include "../float_fixture.h"
#include <vector>

namespace query32 {
using U=std::uint32_t;
using bvser32::Word;
using floats::Bits;
struct Query {
    U storage[0x34/4]{};
    U p=P(storage);
    explicit Query(U brain) { if (Call(0x856110,{},{p,brain})!=p) std::abort(); }
    Query(const Query&)=delete;
    ~Query() { Call(0x856190,{},{p}); }
    void Reset() { Call(0x856210,{0,0,0,0,p}); }
    template<class Point> void Set(const std::vector<Point>& v) {
        static_assert(sizeof(Point)==12);
        U start=P(v.data()),end=start+12*v.size(),list[]{0,start,end,end};
        Call(0x857c90,{p+0x10},{P(list)});
    }
    template<class Point> Point First() {
        static_assert(sizeof(Point)==12);
        Point value{};
        Call(0x856550,{0,0,0,0,p});
        std::memcpy(&value,storage+1,12);
        return value;
    }
    U Count() const { return (storage[10]-storage[9])/32; }
};
} // namespace query32
