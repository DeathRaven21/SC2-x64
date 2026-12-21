#pragma once
#include "aniresource_fixture.h"
namespace cmdbuild {
using anires::U;
using anires::Check;
inline int Result(U n) { return int(n*48271u+0x7fffffe0u); }
inline void State(int ret,int state) { std::printf("%d.%d ",ret,state); }

template<class Driver> int Cases(U rounds,const char* path) {
    Driver::Init();
    {
        Driver d;
        for (U n=0;n<rounds;++n) {
            anires::sequence=n;
            d.RunBuild(n);
            FILE* file=std::fopen(path,"w+b");
            Check(file);
            d.Save(file,n);
            std::rewind(file);
            for (int c;(c=std::fgetc(file))!=EOF;) std::printf("%02x",c);
            std::rewind(file);
            d.Load(file,n);
            Check(std::fgetc(file)==EOF);
            std::fclose(file);
            std::puts("");
        }
    }
    Check(!std::remove(path));
    Driver::Finish();
    return 0;
}
} // namespace cmdbuild
