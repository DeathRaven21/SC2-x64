#pragma once
#include "simarmy_fixture.h"

namespace strategypoints {
using simarmy::Require;
using simarmy::U;
struct Sample {
    U i;
    U IntelCount() const { return i%17; }
    U Count() const { return (i/17)%19; }
    float Value(U j,U component) const {
        return (int((i*101+j*23+component*7)%4093)-2050)*.03125f;
    }
    template<class T> void FillIntel(T& p,U j) const {
        p.mRadar=i*4097+j;
        p.mSonar=0xfffffffeu-j;
        p.mLOS=0x80000000u+i*1024-j;
        p.mPosition={Value(j,0),Value(j,1),Value(j,2)};
    }
    template<class T> void Fill(T& p,U j) const {
        p.position={Value(j,3),Value(j,4),Value(j,5)};
        p.priority=Value(j,6);
        p.distance=Value(j,7);
        p.threat=Value(j,8);
    }
    template<class T> void CheckIntel(const T& p,U j) const {
        T ref{};
        FillIntel(ref,j);
        Require(p.mRadar==ref.mRadar && p.mSonar==ref.mSonar && p.mLOS==ref.mLOS);
        Require(p.mPosition.x==ref.mPosition.x && p.mPosition.y==ref.mPosition.y && p.mPosition.z==ref.mPosition.z);
    }
    template<class T> void Check(const T& p,U j) const {
        T ref{};
        Fill(ref,j);
        Require(p.position.x==ref.position.x && p.position.y==ref.position.y && p.position.z==ref.position.z);
        Require(p.priority==ref.priority && p.distance==ref.distance && p.threat==ref.threat);
    }
};
} // namespace strategypoints
