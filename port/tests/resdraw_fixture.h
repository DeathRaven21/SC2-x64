#pragma once
#include "skirmres_fixture.h"

namespace resdraw {
using namespace skirmres;
inline void Text(U x,U y,const char* text,U height,U color) {
    Value(x);Value(y);Value(height);Value(color);
    std::printf("[%s]\n",text);
}
template<class Fixture> int Cases(int argc,char** argv) {
    int count=argc>1 ? std::atoi(argv[1]):256;
    for (int i=0;i<count;++i) {
        Fixture f;
        if (i%3==0) f.Draw();
        for (U r:{Mass,Energy}) {
            for (U k=0;k<U(i+3*r)%9;++k) {
                float percent=float((i+k)%6)*.125f;
                float cap=k==2 ? -1.f:float((3*i+k)%13)*.03125f;
                f.Add(k,r,percent,cap);
                f.Credit(.125f+float((5*i+k)%29)*1.125f,k,r);
            }
            f.Credit(float(i%41)*1.739f,Slush,r);
        }
        for (U j=0;j<U(i)%5;++j) f.Reserve(j,2.125f+j,4.875f+j,All);
        f.Draw();
        if (i%7==0) {
            f.Release(0);
            f.Draw();
        }
        f.Dump();
        std::puts("");
    }
    return 0;
}
} // namespace resdraw
