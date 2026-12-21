#pragma once
#include "aniresource_fixture.h"
#include "float_fixture.h"
#include <algorithm>
#include <array>

namespace unitids {
using anires::U;
using anires::Check;
struct Source {
    U id[27];
    U count;
    std::array<int,44> picks{};
    explicit Source(U i) {
        floats::Random r{i+0x61df40};
        for (auto& x:id) x=r.Next();
        count=i%28;
        for (auto& p:picks) p=int(r.Next()%10)-2;
    }
};
template<class V> void RunCase(U n) {
    V a(0),b(1),c(2);
    for (U i=0;i<n;++i) {
        anires::sequence=i;
        Source src(i);
        a.Reset(i);
        Check(a.Size()==0 && a.Capacity()==8);
        if (i%3==1) a.Reserve(9+i%11);
        for (U j=0;j<src.count;++j) a.Push(src.id[j]);
        a.Insert(src.count/2,src.id+3,1+i%5);
        a.Insert(a.Size()-1,src.id,7);
        a.Erase(1,i%7);
        a.Trace();
        b.Assign(a);
        c.Assign(b);
        b.Assign(b);
        c.Erase(0,c.Size());
        Check(!c.Size());
        c.Insert(0,src.id,src.count);
        a.Assign(c);
        b.Trace();
        a.Trace();
        V copy(a);
        copy.Append(src);
        copy.Trace();
        if ((i&3)==1) copy.Clear();
        b.Assign(copy);
        b.Trace();
        std::putchar('\n');
    }
}
inline void Begin(U size,U cap) { std::printf("%u %u ",size,cap); }
inline void Value(U v) { std::printf("%08x",v); }
} // namespace unitids
