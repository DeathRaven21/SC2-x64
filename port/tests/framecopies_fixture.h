#pragma once
#include "stisound_fixture.h"
#include <initializer_list>

namespace framecopies {
using sticmd::U;
using sticmd::Float;
using sticmd::Value;
using sticmd::Show;
inline void Check(bool good,int line=__builtin_LINE()) {
    if (!good) { std::fprintf(stderr,"framecopies line %d\n",line); std::abort(); }
}
enum Kind : unsigned { Sound,Shake,Follow,Upgrade,Light,Pose,Scene };
inline std::string Text(U i) {
    return std::string(i%17 ? 1+i%43:0,char('A'+i%26));
}
inline void SceneText(const char* s) {
    Show(bool(s));
    if (s) sticmd::Payload(s,U(std::strlen(s)));
}
inline void Fields(U* dest,U seed,Kind k) {
    if (k==Shake) {
        for (U i=0;i<7;++i) dest[i]=Float(seed,i);
    } else {
        dest[0]=Value(seed,1);
        if (k==Follow || k==Upgrade) dest[1]=Value(seed,2);
        if (k==Follow) dest[2]=Float(seed,3);
    }
}

template<Kind K,template<Kind> class Driver> void Trial(U i) {
    using V=Driver<K>;
    const U count=3+i%6;
    V full(count,i*5),one(1,i*5+8),empty(0,0);
    V copy(full),zero(empty);
    copy.Trace();
    zero.Trace();
    full.Assign(full);
    full.Trace();
    copy.Assign(one);
    copy.Trace();
    copy.Assign(full);               // grow into existing storage
    copy.Trace();
    one.Assign(full);                // replace an undersized allocation
    one.Trace();
    if constexpr (K==Sound || K==Pose || K==Scene) {
        const U first=i%(count-1),last=first+1+(i/3)%(count-first);
        one.Erase(first,last);
        one.Trace();
        copy.Erase(first,first);
        copy.Trace();
    }
    copy.Assign(empty);
    copy.Trace();
    full.Trace();
}

template<template<Kind> class Driver> int Cases(int argc,char** argv) {
    const U n=argc>1?U(std::atoi(argv[1])):512;
    for (U i=0;i<n;++i) {
        Show(i);
        Trial<Sound,Driver>(i);
        Trial<Shake,Driver>(i);
        Trial<Follow,Driver>(i);
        Trial<Upgrade,Driver>(i);
        Trial<Light,Driver>(i);
        Trial<Pose,Driver>(i);
        Trial<Scene,Driver>(i);
        std::putchar('\n');
    }
    return 0;
}
} // namespace framecopies
