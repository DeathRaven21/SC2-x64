#pragma once
#include "simarmy_fixture.h"

namespace positionser {
using simarmy::U;
using simarmy::Require;
struct Sample {
    U i;
    U Mode() const { return i%7; }
    bool Link() const { return (i/7)%3!=0; }
    U Count() const { return (11*i+1)%19; }
    bool Filter() const { return Mode()==2; }
    template<class T> T Point(U n) const {
        return {float(int(n%9)-4),float(i*2+n)*0.125f,float(int((n+i)%7)-3)};
    }
    template<class T> void Check(const T& t,U n) const {
        auto p=Point<T>(n);
        Require(t.x==p.x && t.y==p.y && t.z==p.z);
    }
    template<class T> void Print(const T& t) const {
        std::printf(" %g %g %g",double(t.x),double(t.y),double(t.z));
    }
};
} // namespace positionser
