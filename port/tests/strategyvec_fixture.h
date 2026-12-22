#pragma once
#include "teamvector_fixture.h"

namespace strategyvec {
using teamvector::U;
using teamvector::Value;
using teamvector::Float;
using teamvector::Show;
enum Kind { Defense,Intel,Target };
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"strategyvec line %d\n",line);std::abort(); }
}

template<class Driver> void Trial(U seed) {
    teamvector::Trial<Driver>(seed);
    // A no-op reserve and self assignment must leave raw float bits alone.
    // Assignment to another vector and growth must load each written float.
    Driver raw(6,seed),shorter(2,seed+2),larger(9,seed+4);
    Driver growing(8,seed+1);
    growing.Resize(9);
    growing.Resize(8);
    growing.Trace();
    raw.Reserve(4);
    raw.Assign(raw);
    raw.Trace();
    larger.Assign(raw);
    larger.Trace();
    shorter.Reserve(12);
    shorter.Assign(raw);
    shorter.Trace();
    raw.Reserve(12);
    raw.Trace();
    raw.Insert(seed%7,3,seed%6);
    raw.Trace();
    Driver small(3,seed+6);
    small.Assign(larger);
    small.Trace();
    small.Insert(0,1,3);
    small.Trace();
}

template<template<Kind> class Driver> int Cases(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):512;
    for (U i=0;i<n;++i) {
        Show(i);
        Trial<Driver<Defense>>(i);
        Trial<Driver<Intel>>(i+3);
        Trial<Driver<Target>>(i+7);
        std::putchar('\n');
    }
    Driver<Defense>::Limits();
    Driver<Intel>::Limits();
    Driver<Target>::Limits();
    return 0;
}
} // namespace strategyvec
