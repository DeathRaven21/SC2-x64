#pragma once
#include "float_fixture.h"

namespace reskeys {
using U=std::uint32_t;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"reskeys:%d\n",line);std::abort(); }
}
inline void Emit(U value) { std::printf("%x,",value); }
struct Trial {
    U i;
    U Size() const {
        constexpr U counts[]{0,1,2,5,10,20,31,32,33,40,41,42,63,64,97,127};
        return counts[i%16];
    }
    U Depth() const { return (i/16)%3==0 ? 0:(i/16)%3==1 ? 1:Size(); }
    U Key(U j) const { return j*7+i%3; }
    U Index(U j) const { return i%5==0 ? j:(j*7+i)%(j+1); }
    bool Set(U j) const { return i%7!=1 && (j+i)%9; }
    float Amount(U j) const { return i%4 ? float(int((j*13+i)%11)-5):float(j); }
};
template<class Driver> int Cases(int argc,char** argv) {
    U n=argc>1 ? U(std::atoi(argv[1])):512;
    floats::Random random{0x959c40};
    for (U i=0;i<n;++i) {
        Driver d;
        Trial t{i};
        for (U j=0;j<t.Size();++j) {
            U k=t.Key(j);
            if (t.Set(j)) d.Set(k,t.Amount(j));
            d.Insert(t.Index(j),k);
        }
        d.Sort(t.Depth());
        for (U j=0;j<96;++j) {
            d.Append(random.Next());
            if (j>1 && (i+j)%5<3) d.Pop();
        }
        d.Drain();
        std::puts("");
    }
    Driver::Limits();
    return 0;
}
} // namespace reskeys
