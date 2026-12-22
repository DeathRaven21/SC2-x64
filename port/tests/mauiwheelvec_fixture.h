#pragma once
#include "sticommand_fixture.h"

namespace wheelvec {
using namespace sticmd;

template<class Vector>
void Sequence(U seed) {
    Vector v;
    for (U i=0;i<=12+seed%19;++i) {
        U raw[8];
        for (U k=0;k<8;++k) raw[k]=Float(seed+i,k);
        U at=i && (seed+i)%3==0 ? (seed*37+i)%i:i;
        bool append=at==i && (seed+i)%4!=0;
        bool alias=i && (seed+3*i)%5<2;
        if (i && (i%4)==0) {
            // Rewrite the previous tail to distinguish a byte move from FLD.
            std::memcpy(v.At(i-1),raw,Vector::width);
        }
        v.Insert(at,alias ? v.At((seed+7)%i):raw,append);
        Check(v.Size()==i+1);
        Show(v.Capacity());
        if (i==5 || i==11 || i==12+seed%19) Raw(v.At(0),v.Size()*Vector::width);
    }
}
template<template<bool> class Driver>
int Cases(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):512;
    for (U i=0;i<n;++i) {
        Sequence<Driver<false>>(i);
        Sequence<Driver<true>>(i);
        std::puts("");
    }
    Driver<false>::Limits();
    Driver<true>::Limits();
    return 0;
}
} // namespace wheelvec
