#pragma once
#include <cstdint>
#include <cstdlib>
#include <cstdio>

namespace weakqueues {
using U=std::uint32_t;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"weakqueues line %d\n",line);std::abort(); }
}
inline void Show(U value) { std::printf("%x ",value); }
template<class Driver> void Trial(U seed) {
    Driver d;
    d.Resize(0,4);
    d.Resize(1,1);
    for (U i=0;i<4;++i) d.Set(0,i,(seed+3*i)%5);
    d.Set(1,0,1+seed%4);
    d.Copy(2,0);
    d.Copy(3,4);
    d.Trace();
    d.Reserve(0,10+seed%4);
    d.Insert(0,3,4,1);
    d.Trace();
    d.Insert(0,1,2,6);
    d.Trace();
    d.Insert(0,7,1+seed%8,seed%10);
    d.Trace();
    d.Reserve(0,21+seed%6);
    d.Reserve(0,1);
    d.Trace();
    d.Assign(0,0);
    d.Assign(0,1);
    d.Trace();
    d.Assign(0,2);
    d.Trace();
    d.Assign(1,2);
    d.Trace();
    d.Erase(0,1,3);
    d.Resize(1,2);
    d.Trace();
    d.Assign(2,4);
    d.Trace();
    d.Clear();
}
template<template<bool> class Driver> int Cases(int argc,char** argv) {
    const U n=argc>1?U(std::atoi(argv[1])):512;
    for (U i=0;i<n;++i) {
        Show(i);
        Trial<Driver<false>>(i);
        Trial<Driver<true>>(i*7);
        std::putchar('\n');
    }
    Driver<false>::Limits();
    Driver<true>::Limits();
    return 0;
}
} // namespace weakqueues
