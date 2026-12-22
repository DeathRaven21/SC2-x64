#pragma once
#include "sticommand_fixture.h"

namespace teamvector {
using sticmd::U;
using sticmd::Value;
using sticmd::Float;
using sticmd::Show;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"teamvector line %d\n",line);std::abort(); }
}
template<class Driver> void Trial(U i) {
    Driver d(4,i),one(1,i+7),empty(0,i);
    Driver copy(d),none(empty);
    copy.Trace();
    d.Assign(d);
    d.Trace();
    d.Reserve(12);
    d.Insert(3,4,2);
    d.Trace();
    d.Insert(1,2,6);
    d.Trace();
    d.Insert(7,0,3);
    d.Insert(5,3+i%8,i%10);
    d.Trace();
    d.Resize(3);
    d.Trace();
    d.Reserve(23);
    d.Assign(one);
    d.Trace();
    d.Assign(copy);
    d.Trace();
    one.Assign(copy);
    one.Trace();
    one.Assign(empty);
    one.Trace();
    d.Assign(empty);
    d.Trace();
    copy.Trace();
    copy.Append(1);
    copy.Trace();
    copy.Append(3);
    copy.Trace();
    none.Trace();
}
template<template<bool> class Driver> int Cases(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):512;
    for (U i=0;i<n;++i) {
        Show(i);
        Trial<Driver<false>>(i);
        Trial<Driver<true>>(i*7+i/5);
        std::putchar('\n');
    }
    Driver<false>::Limits();
    Driver<true>::Limits();
    return 0;
}
} // namespace teamvector
