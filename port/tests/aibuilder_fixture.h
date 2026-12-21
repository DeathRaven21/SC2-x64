#pragma once
#include "builderarm_fixture.h"
#include <cstring>

namespace aibuilder {
using namespace builderarm;
constexpr const char* setup="unit={n=0};function unit:OnPrepareArmToBuild() self.n=self.n+1 end";
struct Data {
    U round,flags,kind;
    float q[4],p[3],x,z;
    explicit Data(U n) : round(n),flags((n*7919u+321u)^(n>>3)),kind(n%46) {
        floats::Random rng{n+7447};
        for (auto& f:q) f=rng.Value()/128;
        for (auto& f:p) f=rng.Value();
        if (!(n%8)) { q[0]=1;q[1]=q[2]=q[3]=0; }
        x=rng.Value();z=rng.Value();
    }
    bool Bit(U i) const { return (flags>>i)&1; }
    bool Enabled() const { return round%9!=0; }
    bool Rally() const { return round%7!=0; }
    int Arms() const { return 2+round%5; }
    const char* Name(U i,U axis) const {
        static const char* names[]{"joint_0","joint_1","joint_2","joint_3","joint_4","not-a-valid-bone"};
        return i>0 && i%3==1 && round%4==axis ? names[5] : names[(axis+i)%5];
    }
    float Yaw(int i) const { return i==0?3:x; }
    float Pitch(int i) const { return i==0?6:z; }
    bool Auto(int i) const { return i==0 || ((round+i)&1); }
};
inline U Category(const char* name) {
    const char* names[]{"FERRYBEACON","TRANSPORTATION","AIRSTAGINGPLATFORM"};
    for (U i=0;i<3;++i) if (!std::strcmp(names[i],name)) { Show(0xb0+i);return i; }
    std::abort();
}
template<class Driver> int Cases(int argc,char** argv) {
    Driver::Setup();
    int n=argc>1?std::atoi(argv[1]):256;
    for (int i=0;i<n;++i) {
        Show(i);
        Data data(i);
        scmtest::trial=i;
        scmtest::Generate(7*(i+1));
        Driver d(data);
        d.Positions();
        d.Commands();
        d.Rally();
        d.Arms();
        d.Finish();
        std::puts("");
    }
    return 0;
}
} // namespace aibuilder
