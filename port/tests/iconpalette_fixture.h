#pragma once
#include "float_fixture.h"
#include <cstdlib>
#include <string>

namespace iconpalette {
using U=std::uint32_t;
using floats::Print;
template<class Check> int Run(int argc,char** argv,Check check) {
    int n=argc>1 ? std::atoi(argv[1]) : 128;
    constexpr const char* colors[]={"Red","ffffaa","FFA012BE","0055ff","DarkGreen","a8fF932a",
                                    "LightGrey","00FFCCDD","Blue","ff333333"};
    for (int i=0;i<n;++i) {
        std::string script="GameColors={TeamColorMode={";
        int k=i%10;
        for (auto key:{"Self","Ally","Enemy","Neutral"}) {
            script+=key;
            script+="='";
            script+=colors[k];
            script+="',";
            k=(k+1+(i/10)%5)%10;
        }
        script+="}, UnidentifiedColor='";
        script+=colors[(k+i/50)%10];
        script+="'}";
        Print(U(i));
        check(script);
        std::puts("");
    }
    return 0;
}
} // namespace iconpalette
