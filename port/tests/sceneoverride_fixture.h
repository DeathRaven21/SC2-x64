#pragma once
#include "float_fixture.h"
#include <string>

namespace sceneoverride {
using U=unsigned;
inline const char* names[]{"ren_ShowSkeletons","fogOfWarOverride","depthOfFieldOverride","shadowDepthOverride"};
inline void Check(bool test) { if (!test) std::abort(); }
inline void Skeleton(bool visible) { std::printf("callback %u ",unsigned(visible)); }
template<class T>
int Run(int argc,char** argv) {
    floats::Random random{0xf06ac1};
    U n=argc>1?std::atoi(argv[1]):512;
    T console;
    console.Report();
    const char* words[]{"true","TRUE","fAlSe","false","truex","1","0","unknown","very_long_boolean_string"};
    const char* values[]{"-2.5","123.5more","-0","abc","4.25","3.25e-032","+2","-1234567890.123456789"};
    for (U i=0;i<n;++i) {
        console.Bind(i&1);
        console.Execute(i%3?"ren_showSkeletons":"ren_showSkeletons ignored");
        for (U k=1;k<4;++k) {
            std::string command=names[k];
            if (i%17) command+=" "+std::string(words[random.Next()%9]);
            unsigned count=k==2?7:1;
            switch (i%7) {
            case 0: count=0;break;
            case 1: ++count;break;
            case 2: --count;break;
            }
            if (i%17==0) count=0;
            while (count--) {
                command+=" ";
                command+=k==1?words[random.Next()%9]:values[random.Next()%8];
            }
            console.Execute(command.c_str());
        }
        console.Report();
    }
    return 0;
}
} // namespace sceneoverride