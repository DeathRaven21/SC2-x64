#pragma once
#include "simarmy_fixture.h"

namespace strategyteam {
using simarmy::Require;
using simarmy::U;
struct Sample {
    U i;
    U Members() const { return i%13; }
    U Targets() const { return i%9+1; }
    U Alerts() const { return i*11%17; }
    U Member(U j) const { return j==2 ? ~0u : j*17+i; }
    U Leader() const { return i&1 ? i*19:~0u; }
    U Target() const { return i&2 ? ~0u:0x80000000u+i; }
    template<class T> T Alert(U j) const {
        return {j%2 ? i:~i,{float(i)*.125f,float(j)-8,float(i+j)*-.25f},
                0xffffffffu-i*17-j,float(i)*.5f+1,float(j)*.75f-3,(i+j)&1};
    }
    template<class T> void Check(const T& p,U j) const {
        auto q=Alert<T>(j);
        Require(p.army==q.army && p.expiry==q.expiry && p.priority==q.priority && p.magnitude==q.magnitude);
        Require(p.air==q.air && p.position.x==q.position.x && p.position.y==q.position.y && p.position.z==q.position.z);
    }
};
} // namespace strategyteam
