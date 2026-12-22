#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace formbegin {
using U=std::uint32_t;
inline void Check(bool ok) { if (!ok) std::abort(); }
inline U Bits(float f) { U value; std::memcpy(&value,&f,sizeof(f));return value; }
struct Plan {
    U i;
    bool Has(U j) const { return i&(1u<<j); }
    bool Expire(U j) const { return (i/5)&(1u<<j); }
    U Movement(U j) const { return (i+j*5)%4?2:(i+7*j)%11; }
    bool Start() const { return (i/16)%2; }
    int Index() const { return int(i%8)-1; }
    U Count() const { return (i/3)%7; }
};
template<class Host> int Run(int count) {
    for (U i=0;i<U(count);++i) {
        std::printf("%u",i);
        Plan p{i};
        Host h;
        h.Trace();
        h.Load(p);
        h.Start(p.Start());
        h.Trace();
        h.Classify();
        h.Cycle();
        h.Trace();
        h.Clear();
        h.Trace();
        h.Start(true);
        h.Trace();
        h.Start(false);
        h.Cycle();
        h.Trace();
        std::puts("");
    }
    return 0;
}
} // namespace formbegin
