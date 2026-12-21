#pragma once
#include "float_fixture.h"
#include <algorithm>

namespace beamgeom {
using namespace floats;
inline void Check(bool ok) { if (!ok) std::abort(); }
struct Case {
    float values[44],parameters[2],repeat,time;
    bool separate;
    unsigned capacity,index;

    Case(Random& r,int i) {
        for (auto& v:values) v=r.Value()/200;
        for (auto& v:parameters) v=FromBits(r.Next());
        repeat=i%3 ? r.Value() : 0;
        time=r.Value()/400;
        separate=(i&1)!=0;
        const unsigned sizes[]{0,1,3,4,5,7,8,9,15};
        capacity=sizes[i%9];
        index=r.Next()%5;
        switch ((i/2)%20) {
        case 0: // Exact match, non-unit
            std::copy_n(values,4,values+7);
            break;
        case 1:
            std::copy_n(values,4,values+7);
            values[7]+=1.e-6f;
            break;
        case 2:
            for (int j=0;j<4;++j) values[j+7]=-values[j];
            break;
        case 3:
            std::fill_n(values,4,0.f);
            time=0;
            break;
        case 4:
            std::fill_n(values,28,0.f);
            std::copy_n(values+29,3,values+32);
            break;
        case 5:
            std::fill_n(values,35,0.f);
            values[0]=values[7]=values[14]=values[21]=1;
            values[32]=i&4 ? 1.e-6f : 1.01e-6f;
            break;
        case 6:
            values[0]=1.e30f;
            values[7]=1.e29f;
            break;
        case 7: time=FromBits(0x80000000u); break;
        case 8: time=-10; values[28]=1; break;
        case 9: time=10; values[28]=1; break;
        case 10:
            values[35]=FromBits(0x7f800001u);
            values[43]=FromBits(0xff800001u);
            break;
        case 11:
            repeat=FromBits(0x7fc00011);
            break;
        case 12:
            values[1]=FromBits(0x7fc00042);
            break;
        case 13: time=FromBits(0x7fc00234); break;
        case 14: time=FromBits(0xff800000); break;
        case 15:
            values[0]=1; values[1]=values[2]=values[3]=0;
            values[7]=0; values[8]=1; values[9]=values[10]=0;
            break;
        }
    }
};
void Test(const Case&);
inline int Run(int argc,char** argv) {
    Random r{0x4be0b0};
    int n=argc>1 ? std::atoi(argv[1]) : 1024;
    for (int i=0;i<n;++i) {
        Test(Case(r,i));
        std::puts("");
    }
    return 0;
}
} // namespace beamgeom
