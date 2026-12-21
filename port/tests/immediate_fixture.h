#pragma once
#include "cmddb_fixture.h"

namespace immediate {
using namespace commanddb;
constexpr U limit=10;
inline U Slots(U n,U index) {
    if (n%13==10 || index==3) return 501;
    if (index==4) return 500;
    return (index+n)%4;
}
inline U Sample(U n,U index) {
    switch (index) {
    case 0: return n%2 ? 0x1234000+n : 0xff000000+n;
    case 1: return ~0u;
    case 3: return n%7==4 ? 9 : 12;
    case 4: case 9: return 2;
    case 5: case 10: return 0xf0000000;
    case 14: return n;
    case 28: case 29: return n%8+1;
    default: return (n+index)%4 ? Bits(float(n)-3.25f*index) : 0xff801234u+index;
    }
}
inline U Cell(U n,U j) { return 517*n-37*j; }
inline U Id(U n,U j) { return 0x80000000u+300*n+j; }

template<class Driver> int Cases(U count,const char* logName) {
    for (U n=0;n<count;++n) {
        auto* log=std::fopen(logName,"w+b");
        Check(log);
        {
            Driver d(n,n%5==3?nullptr:log);
            d.Order(n);
            for (U i=0;i<n%(limit+1);++i)
                d.Add(i,Id(n,i),Slots(n,i),i%7==2,i%4==1,i%5==1);
            d.Issue();
        }
        std::rewind(log);
        for (int c;(c=std::fgetc(log))!=EOF;) std::putchar(c);
        std::fclose(log);
        std::puts("");
    }
    std::remove(logName);
    return 0;
}
} // namespace immediate
