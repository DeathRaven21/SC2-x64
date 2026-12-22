#pragma once
#include "scm_fixture.h"

namespace meshlods {
using namespace scmtest;
using floats::Bits;

constexpr U Models=4,Missing=Models,Limit=10;
constexpr const char* Paths[]{"/a.scm","/models/distant/medium.scm","/c.scm","/models/distant/far.scm","/absent.scm"};
inline U Index(const char* name) {
    for (U i=0;i<=Models;++i) if (!std::strcmp(name,Paths[i])) return i;
    std::abort();
}
inline void GenerateModel(U index) {
    U seed=(trial+index*13)*5+2+(trial+index)%3;
    Generate(seed);
}
struct Description {
    U count,paths[Limit]{};
    float cutoffs[Limit]{};
    bool complete=true;
    explicit Description(U pass) : count((trial+pass*7)%Limit) {
        for (U i=0;i<count;++i) {
            paths[i]=(trial+3*i+pass)%Models;
            cutoffs[i]=float(int(trial%19)-7)*.125f+float(i)*28;
            if ((trial+pass)%7==0 && i==trial%count) {
                paths[i]=Missing;
                complete=false;
            }
        }
    }
};
inline void Level(U source,U primary,U copy,U ordinal,U immune,U cutoff,U last) {
    std::printf("%u%u%u/%u/%u/%08x/%u ",source,primary,copy,ordinal,immune,cutoff,last);
}
template<class Driver> int Run(int argc,char** argv) {
    Driver::Setup();
    U n=argc>1 ? U(std::atoi(argv[1])) : 512;
    for (trial=0;trial<n;++trial) {
        std::printf("%u ",trial);
        Driver d;
        d.Insert();
        d.Load();
        std::puts("");
    }
    Driver::Finish();
    return 0;
}
} // namespace meshlods
