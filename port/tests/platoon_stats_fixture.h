#pragma once
#include "platoon_order_fixture.h"

namespace platStats {
using namespace porder;
constexpr int width=16;
constexpr int stride=width+1;
struct Case {
    int i;
    float Guard(int unit) const { return float((i+unit*11)%65-8)*.25f; }
    float Radius(int unit) const { return float((i*7+unit*13)%100-10); }
    bool Enabled(int unit) const { return (unit+3*i)%4!=1; }
    int Threat(int unit,int j) const { return (i*731+unit*654+j*31337)%160000-59000; }
    bool Water() const { return i%11!=0; }
    bool Checks() const { return i%7!=0; }
    float Sea() const { return i%5==1?0.f:i%5==2?50.f:2.5f; }
    void Fill(std::uint16_t* output) const {
        for (int j=0;j<stride*stride;++j)
            output[j]=std::uint16_t(((j*7+13*i)^(j*37+i))%1000);
    }
};
template<class Test> int Cases(int argc,char** argv) {
    int count=argc>1?std::atoi(argv[1]):512;
    for (int i=0;i<count;++i) {
        Value(i);
        Test test(Case{i});
        test.Compare();
        for (int size:{0,1,2,3,4,5,6,12,20,40}) {
            int x=(i*3+size)%24-4,z=(i*7+size)%24-4;
            test.Resolve(x,z,size);
        }
        std::puts("");
    }
    return 0;
}
} // namespace platStats
