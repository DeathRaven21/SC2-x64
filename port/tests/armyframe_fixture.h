#pragma once
#include "armyvariable_fixture.h"

namespace armyframe {
using U=unsigned;
using armyvariable::Bits;
using armyvariable::Check;
inline void Show(U v) { std::printf("%x ",v); }
inline void Text(const char* p) {
    for (;*p;++p) std::printf("%02x",unsigned(static_cast<unsigned char>(*p)));
    std::putchar(' ');
}
inline void Changed(U id) { std::printf("!%x ",id); }
inline void Economy(const void* value) {
    U data[21];
    std::memcpy(data,value,sizeof data);
    for (auto v:data) Show(v);
}
struct Trial : armyvariable::Sample {
    explicit Trial(U n):Sample(n) {}
    U Technologies() const { return i%9; }
    U Key(U k) const { return ((k*5+7)%13)*101+3; }
    std::string Name(U k) const { return std::string((k*7+i)%44,char('a'+k)); }
    U Budget(U k) const { return (k+i)%7; }
    U Focus(U step) const { return (i+step)%4<2?0:(i+step)%4==2?1:~0u; }
    U Level(U j,U step) const {
        return i%11==0 ? ~0u : (j+step*5+i)%9;
    }
};
template<class Driver> int Run(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):512;
    for (U i=0;i<n;++i) {
        Show(i);
        Driver driver;
        Trial s(i);
        driver.Initialize(s);
        for (U k=0;k<4;++k) driver.Tick(s,k);
        std::putchar('\n');
    }
    return 0;
}
} // namespace armyframe
