#pragma once
#include "usermesh_fixture.h"

namespace meshmotion {
using namespace scmtest;
using floats::Bits;
struct Sample : usermesh::Sample {
    float scale3[3]{scale,scale*(1+trial%4)*.5f,trial%5 ? 1.f : .5f};
    float expand[3]{1.25f,.5f,1.75f};
    float root[7]{.5f,-.5f,.5f,.5f,11,12,-3};
    float offset[7]{.5f,.5f,.5f,-.5f,-1,.25f,3};
    bool animated=trial%2,attached=trial%5>=2,skeleton=trial%3!=0;
    bool lock=trial%7>=4;
    Sample() {
        if (trial%2) for (auto* p:{start,end,root}) {
            p[4]+=32;
            p[6]+=48;
        }
        if (trial%6==3 || trial%11==10) std::memcpy(end,start,sizeof end);
        if (trial%19==0) {
            start[0]=.25f;
            std::memcpy(end,start,sizeof end);
        }
        if (trial%29==7) fraction=-0.f;
    }
    int Bone(int count) const {
        if (!count || trial%7==1) return -1;
        return trial%4==3 ? count : int(trial%count);
    }
};

template<class Driver> int Run(int argc,char** argv) {
    Driver::Setup();
    const auto count=argc>1 ? U(std::atoi(argv[1])) : 1024;
    for (trial=0;trial<count;++trial) {
        Sample s;
        s.GenerateLevel(0);
        std::printf("%04u ",trial);
        Driver::Test(s);
        std::puts("");
    }
    return 0;
}
} // namespace meshmotion
