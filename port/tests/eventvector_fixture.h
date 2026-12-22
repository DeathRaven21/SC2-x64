#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>

namespace eventvector {
using U=std::uint32_t;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"eventvector line %d\n",line);std::abort(); }
}
enum class Link { Event,Response,Platoon,Item };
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
    d.Swap(copy,i%7);
    d.Trace();
    d.Swap(d,i%7);
    d.Swap(copy,i%7);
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
template<template<Link> class Driver> int Cases(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):512;
    for (U i=0;i<n;++i) {
        Show(i);
        Trial<Driver<Link::Event>>(i);
        Trial<Driver<Link::Response>>(i*3+7);
        Trial<Driver<Link::Platoon>>(i*5+1);
        Trial<Driver<Link::Item>>(i*7+2);
        std::putchar('\n');
    }
    Driver<Link::Event>::Limits();
    Driver<Link::Response>::Limits();
    Driver<Link::Platoon>::Limits();
    Driver<Link::Item>::Limits();
    return 0;
}
} // namespace eventvector
