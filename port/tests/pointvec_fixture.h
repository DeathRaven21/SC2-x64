#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace pointvec {
using U=std::uint32_t;
inline void Check(bool ok) { if (!ok) std::abort(); }
inline void Show(U n) { std::printf("%x ",n); }
struct Point { U x,y; };
inline Point Seed(U i) {
    const U values[]={0,0x80000000,0x7f812345,0xff8abcde,0x7fc33333,0xff800000,0x7f800000,
                      0x3f800001,0x00005000,0x40000000,0xc5aa1241};
    return {values[i%11],values[i/3%11]};
}
template<class Driver> int Cases(int argc,char** argv) {
    U n=argc>1?std::atoi(argv[1]):512;
    for (U i=0;i<n;++i) {
        Driver d(i%13,Seed(i));
        Show(i);
        d.Dump();
        d.Shrink(i/5%(i%13+1));
        d.Dump();
        if (d.Size()) d.Set((i/2)%d.Size(),Seed(2));
        d.Insert(d.Size()/2,1+i/7%5,Seed(i+2),false);
        d.Dump();
        d.Insert(i%(d.Size()+1),i/3%4,Seed(i+3),true);
        d.Dump();
        d.Resize(i%19,Seed(i+4));
        d.Dump();
        U first=i%(d.Size()+1),last=first+(i/7)%(d.Size()-first+1);
        d.Erase(first,last);
        d.Dump();
        d.Assign(d);
        Driver src(i/4%23,Seed(i+5));
        if (src.Size()) src.Set(src.Size()-1,Seed(3));
        d.Assign(src);
        d.Dump();
        Driver empty(0,Seed(i));
        d.Assign(empty);
        d.Dump();
        std::putchar('\n');
    }
    Driver::Limits();
    return 0;
}
} // namespace pointvec
