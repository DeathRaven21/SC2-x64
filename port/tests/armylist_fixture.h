#pragma once
#include "simarmy_fixture.h"
#include <fcntl.h>
#include <io.h>

namespace armylist {
using simarmy::U;
using simarmy::Require;
struct Sample {
    U n;
    U Count() const { return n%9; }
    U Prior() const { return (n/9)%11; }
    bool Empty(U index) const { return ((n/11)>>(index%7))&1; }
    U Index(U slot) const { return n*100+slot; }
    bool Forward() const { return n&1; }
    U Pick() const { return Count()?n/9%Count():0; }
};

template<class Driver> int Run(int argc,char** argv) {
    _setmode(_fileno(stdout),_O_BINARY);
    Driver::Register();
    FILE* f=std::tmpfile();
    Require(f!=nullptr);
    int count=argc>1?std::atoi(argv[1]):128;
    for (int i=0;i<count;++i) {
        Sample s{U(i)};
        std::rewind(f);
        { Driver source; source.Write(f,s); }
        auto length=std::ftell(f);
        Require(length>0);
        std::rewind(f);
        for (long j=0;j<length;++j) std::putchar(std::fgetc(f));
        std::rewind(f);
        { Driver copy; copy.Read(f,s); }
        Require(std::ftell(f)==length);
    }
    std::fclose(f);
    Driver::Finish();
    return 0;
}
} // namespace armylist
