#pragma once
#include "sticommand_fixture.h"
#include <initializer_list>

namespace gridvector {
using sticmd::U;
using sticmd::Value;
using sticmd::Float;
using sticmd::Show;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"gridvector line %d\n",line);std::abort(); }
}
inline void Point(void* out,U seed,U index) {
    U words[]{Float(seed,index*3),Float(seed,index*3+1),Float(seed,index*3+2)};
    std::memcpy(out,words,12);
}
template<class Driver> int Cases(int argc,char** argv) {
    const U n=argc>1?U(std::atoi(argv[1])):512;
    for (U i=0;i<n;++i) {
        Show(i);
        Driver d(4,i),small(1,i+7),empty(0,0);
        d.Query(i%4);
        Driver copy(d);
        copy.Trace();
        d.Assign(d);
        d.Trace();
        d.Reserve(10+i%5);
        d.Insert(3,4,2);
        d.Trace();
        d.Insert(1,2,5);
        d.Trace();
        d.Insert(2,0,2);
        d.Insert(5,1+i%8,i%10);
        d.Trace();
        d.Erase(1,4);
        d.Trace();
        d.Reserve(21+i%3);
        d.Assign(small);
        d.Trace();
        d.Assign(copy);
        d.Trace();
        small.Assign(copy);
        small.Trace();
        d.Assign(empty);
        d.Trace();
        copy.Clear();
        copy.Trace();
        std::putchar('\n');
    }
    Driver::Limits();
    return 0;
}
} // namespace gridvector
