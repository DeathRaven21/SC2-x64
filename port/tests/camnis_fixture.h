#pragma once
#include "camref_fixture.h"
#include "float_fixture.h"

namespace camnis {
using camref::Check;
using camref::U;
using floats::Print;

template<class Host> int Cases(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):512;
    Host d;
    const char* results[]{"false","true","nil","0","1","''","{}","function() end",
                          "false,true","true,false","calls%2==1","calls%3==2"};
    for (U i=0;i<n;++i) {
        Print(i);
        std::string script="calls=0 imports=0 function import(path) "
            "assert(path=='/lua/ui/game/gamemain.lua') imports=imports+1 "
            "return {IsNISMode=function(...) assert(select('#',...)==0) calls=calls+1 return ";
        d.Run(script+results[i%12]+" end} end");
        d.Test(27.f+float(i%19),.75f+float(i%12)/64.f);
        d.Run("assert(calls==3 and imports==3)");
        std::puts("");
    }
    return 0;
}
} // namespace camnis