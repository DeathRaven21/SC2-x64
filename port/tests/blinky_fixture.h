#pragma once
#include "float_fixture.h"
#include <cstdio>
#include <cstdlib>
#include <string>

namespace blinky {
using U=std::uint32_t;
using floats::Bits;
using floats::Print;

inline constexpr U ids[]={0,37,71,513,0x90000000u};
inline void Verify(bool ok) { if (!ok) std::abort(); }
inline void Metadata(const char* name,const char* category,const char* help) {
    std::printf("%s %s %s\n",category,name,help);
}
inline void Entry(U id,U visible,U elapsed,U phase,U onTime,U offTime,U duration) {
    Print(id);Print(visible);Print(elapsed);Print(phase);
    Print(onTime);Print(offTime);Print(duration);
}
template<class Test> int Run(int argc,char** argv) {
    const int n=argc>1?std::atoi(argv[1]):256;
    constexpr const char* calls[]={
        "37,.2,.1,2","71,0,3,-1","37,'1.25',false,7","70,11,10,9","513,5,3,1",
        "37.75,-.25,99.9,0,14","'71',nil,0.001,0.8","0,5,10,7","2415919104,4,5,6",
        "71,0.75","","nil,4,nil,9","false,1,2,3","'absent',2,3,4","-1879048192,0,0,1","37"
    };
    Test fixture;
    for (int i=0;i<n;++i) {
        std::string code;
        for (int j=0;j<1+(i%6);++j) {
            code+="AddBlinkyBox(";
            code+=calls[(unsigned(i)+5u*j)&15];
            code+=")\n";
        }
        fixture.Tick(code.c_str(),(i&16)!=0);
        std::puts("");
    }
    return 0;
}
} // namespace blinky
