#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>

namespace eventvector {
using U=std::uint32_t;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"eventvector line %d\n",line);std::abort(); }
}
inline void Show(U v) { std::printf("%u ",v); }
template<class Driver> void Trial(U i) {
    Driver d(4,i),one(1,i+10),empty(0,i);
    Driver copy(d),none(empty);
    d.Reserve(10+i%4);
    d.Insert(3,4,2);
    d.Trace();
    d.Insert(1,2,6);
    d.Trace();
    d.Insert(5,0,3);
    d.Reserve(3);
    d.Insert(7,1+i%9,i%10);
    d.Trace();
    d.Reserve(19+i%7);
    d.Trace();
    d.Assign(d);
    d.Assign(one);
    d.Trace();
    d.Assign(copy);
    d.Trace();
    one.Assign(copy);
    one.Trace();
    one.Assign(empty);
    one.Trace();
    copy.Trace();
    none.Trace();
}
template<template<bool> class Driver> int Cases(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):512;
    for (U i=0;i<n;++i) {
        Show(i);
        Trial<Driver<false>>(i);
        Trial<Driver<true>>(i*3+7);
        std::putchar('\n');
    }
    Driver<false>::Limits();
    Driver<true>::Limits();
    return 0;
}
} // namespace eventvector
