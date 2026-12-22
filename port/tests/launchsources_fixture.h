#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>

namespace launchsources {
using U=std::uint32_t;
inline void Check(bool ok) { if (!ok) std::abort(); }
inline std::string Name(U id) {
    std::string name(id*3%51,char('A'+id%23));
    if (id%2 && name.size()>4) name[3]=0;
    return name;
}
inline void Show(U value) { std::printf("%x ",value); }
inline void Source(U index,const char* str,U len,U id) {
    Show(index);
    for (U i=0;i<len;++i) std::printf("%02x",unsigned(str[i]));
    std::putchar(' ');
    Show(id);
}

template<class Driver> int Cases(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):512;
    for (U i=0;i<count;++i) {
        Driver d;
        d.Resize(9+i%6);
        for (U j=0;j<d.Size();++j) d.Set(j,i*7+j);
        d.Trace();
        d.Erase(2,d.Size()-2);
        d.Insert(3,3,1);         // fewer suffix records than new entries
        d.Trace();
        d.Insert(1,2,6);         // backward shift with an aliased source
        d.Trace();
        d.Insert(4,0,3);
        d.Erase(1,1);
        d.Insert(3,1+i%8,i%9);
        d.Trace();
        d.Resize(3);
        d.Insert(0,15+i%5,2);
        d.Trace();
        d.Resize(0);
        d.Trace();
        std::putchar('\n');
    }
    Driver::Limits();
    return 0;
}
} // namespace launchsources
