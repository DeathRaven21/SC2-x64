#pragma once
#include "float_fixture.h"

namespace uiframevec {
using U=unsigned;
inline void Check(bool value) { if (!value) std::abort(); }
struct Trial {
    U n,size,at,count,overwrite;
    struct Ref { U target,owner; } refs[60];
    Trial(U index,floats::Random& r) : n(index),size(n%23),at(r.Next()%(size+1)),count(r.Next()%20),
        overwrite(r.Next()%(size+1)) {
        for (auto& ref:refs) ref={r.Next()%8,r.Next()%6};
    }
    template<class Vector> void Test() const {
        Vector v(*this);
        v.Fill(size);
        v.Print();
        v.Insert(at,count);
        v.Print();
        v.Backward(size+count,overwrite,n&1);
        v.Print();
        v.Close(n);
        std::puts("");
    }
};
template<class Host> int Run(int argc,char** argv) {
    floats::Random r{0xa4e5b0u};
    U n=argc>1?std::atoi(argv[1]):4096;
    for (U i=0;i<n;++i) Trial(i,r).template Test<Host>();
    return 0;
}
} // namespace uiframevec