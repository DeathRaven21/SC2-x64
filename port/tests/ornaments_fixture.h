#pragma once
#include "usermesh_fixture.h"

namespace ornaments {
using namespace scmtest;
using floats::Bits;
struct Sample : usermesh::Sample {
    static constexpr unsigned Max=4;
    bool HasMesh() const { return trial%5!=0; }
    bool Hidden(unsigned phase) const { return (trial+phase)%11==1; }
    U Count(unsigned phase) const { return (phase==2 ? 1u : 2u)+trial%3; }
    U Id(unsigned phase,unsigned slot) const { return 100+slot+(phase==2 && !slot?200:0); }
    bool Missing(unsigned slot) const { return (trial+slot)%13==9; }
    int Bone(int count,unsigned phase,unsigned slot) const {
        if (!count || (trial+slot)%7==1) return -1;
        return (trial+slot)%4==3 ? count : int((trial+slot+phase)%count);
    }
    float Scale(unsigned phase,unsigned slot) const { return scale*(slot+phase+1)*.5f; }
    float Effect(unsigned phase,unsigned slot) const { return (slot+2*phase)*.125f; }
    bool Shown(unsigned phase,unsigned slot) const { return (trial+phase+slot)%5!=1; }
    bool Lock(unsigned phase,unsigned slot) const { return ((trial+phase+slot)&2)!=0; }
    float root[7]={.5f,.5f,-.5f,-.5f,30,-5,40};
    void Offset(unsigned phase,unsigned slot,float* v) const {
        float b[7]={.5f,.5f,phase==1?.5f:-.5f,.5f,float(slot),.25f+phase,4-slot*.5f};
        std::memcpy(v,b,sizeof b);
    }
};
template<class Driver> int Run(int argc,char** argv) {
    Driver::Setup();
    unsigned count=argc>1 ? unsigned(std::atoi(argv[1])) : 512;
    for (trial=0;trial<count;++trial) {
        Sample s;
        s.GenerateLevel(0);
        std::printf("%04u ",trial);
        Driver::Test(s);
        std::puts("");
    }
    return 0;
}
} // namespace ornaments
