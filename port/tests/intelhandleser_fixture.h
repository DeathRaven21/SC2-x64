#pragma once
#include "aniresource_fixture.h"
#include <cstring>

namespace intelarchive {
using anires::U;
using anires::Check;

struct Sample {
    U i;
    explicit Sample(U n):i(n) { anires::sequence=i; }
    bool Owned() const { return i%17!=0; }
    bool Sensor(U j) const { return (i+j)%6!=0; }
    bool HasGrid(U j) const { return j<6 && (i+j)%7!=1; }
    bool Counter(U j) const { return j>=6; }
    bool Flag(U j) const { return ((i*97u+5)>>(j%10))&1; }
    bool Active(U j) const { return (i+3*j)%5==0; }
    U Radius(U j) const { return (i+j*7)%9; }
    int Step() const { return 1+int(i%3); }
    int Tick(U j) const { return int(i*351487u+j*61)-2048; }
    float Delay(U j) const { return float((i+j)%11)/16; }
    void Center(U j,float* p) const {
        p[0]=float((i*53+j*3)%25);
        p[1]=float(int(i%21)-10)/8;
        p[2]=float((i+j)%17);
    }
    void Expect(U j,const void* p,U radius,int tick,bool active,float delay) const {
        float expected[3];
        Center(j,expected);
        Check(!std::memcmp(expected,p,sizeof expected));
        Check(Radius(j)==radius && Tick(j)==tick && Active(j)==active && Delay(j)==delay);
    }
};
} // namespace intelarchive
