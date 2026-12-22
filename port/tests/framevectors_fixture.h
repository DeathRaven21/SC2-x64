#pragma once
#include <cstdint>
#include <cstdlib>
#include <cstdio>
#include <string>

namespace framevectors {
using U=std::uint32_t;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"framevectors %d\n",line); std::abort(); }
}
struct Trial {
    U i;
    U Size() const { return i%6; }
    U Capacity() const { return Size()+i/6%3; }
    U Keep() const { return (i/7)%(Size()+1); }
    bool Other() const { return i/11%2; }
    bool Shared(U j) const { return (j+i)%3!=0; }
    std::string Name(U j) const { return std::string((i+j*7)%46,char('b'+j%23)); }
};
inline void Show(U size,U allocated,U owners) {
    std::printf(" %u.%u.%u",size,allocated,owners);
}
template<class Driver> int Cases(int argc,char** argv) {
    U n=argc>1 ? U(std::atoi(argv[1])):512;
    for (U i=0;i<n;++i) {
        Driver d{Trial{i}};
        d.Events();
        d.Decals();
        d.Updates();
        std::puts("");
    }
    return 0;
}
} // namespace framevectors
