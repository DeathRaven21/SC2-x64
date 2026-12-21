#pragma once
#include "float_fixture.h"
#include <cstdlib>
#include <string>

namespace iconsets {
using U=std::uint32_t;
using floats::Print;

inline U Label(const char* path) {
    return path?U(std::strtoul(path+1,nullptr,10)):0;
}
inline std::string Script(int i) {
    std::string script="imports=0 function import(path) assert(path=='/lua/ui/game/strategicIcons.lua'); "
                       "imports=imports+1 return {GenericIcons={";
    constexpr const char* names[]={"Land","LandHL","Naval","NavalHL","Air","AirHL","Structure","StructureHL"};
    for (int n=0;n<8;++n) {
        int index=(n+i)%8;
        if (i%17==3 || (i%5==1 && index%2==1)) continue;
        std::string key=names[index];
        if (i%7==2) key="GIT_"+key;
        if (i%7==4) key.front()=char(key.front()+32);
        if (i%7==6) key="['"+std::to_string(index)+"']";
        script+=key+"='i"+std::to_string(i*16+index+1)+".dds',";
    }
    script+="},PauseIcons={";
    if (i%5==3) script+="PauseRest=42";
    else if (i%3!=1) script+="PauseRest='i"+std::to_string(i*16+9)+".dds'";
    script+="},StunnedIcons={";
    if (i%5==2) script+="StunnedRest=false";
    else if (i%4!=2) script+="StunnedRest='i"+std::to_string(i*16+10)+".dds'";
    return script+"}} end";
}
template<class Check> int Run(int argc,char** argv,Check check) {
    int n=argc>1 ? std::atoi(argv[1]) : 128;
    for (int i=0;i<n;++i) {
        Print(U(i));
        check(Script(i));
        std::puts("");
    }
    return 0;
}
} // namespace iconsets
