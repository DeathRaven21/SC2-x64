#pragma once
#include "scm_fixture.h"
#include <string>

namespace maniptest {
using U=std::uint32_t;
using scmtest::Check;
using floats::Bits;
inline void Emit(U value) { std::printf("%x,",value); }

template<class Driver> int Cases(int argc,char** argv,const char* path) {
    Driver::Setup();
    U n=argc>1 ? U(std::atoi(argv[1])):256;
    for (U i=0;i<n;++i) {
        scmtest::trial=i;
        scmtest::Generate(7*(i+1));
        Driver d(i);
        FILE* f=std::fopen(path,"w+b");Check(f);
        d.Save(f);
        auto size=std::ftell(f);
        Check(size>0);
        std::rewind(f);
        for(int c;(c=std::fgetc(f))!=EOF;) std::printf("%02x",c);
        std::rewind(f);
        d.Load(f);
        Check(std::ftell(f)==size);
        std::fclose(f);
        d.Create();
        for (U j=0;j<24;++j) d.Tick(j);
        d.Finish();
        std::puts("");
    }
    std::remove(path);
    Driver::Done();
    return 0;
}
} // namespace maniptest
