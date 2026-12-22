#pragma once
#include "float_fixture.h"

namespace ownerfree {
using U=std::uint32_t;
enum Kind:U { Effects,Map,Construction,Graphs,Skirmish,Random,Terrain,Total };
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) {
        std::fprintf(stderr,"simownerfree line %d\n",line);
        std::abort();
    }
}
inline void Show(U v) { std::printf("%x ",v); }
inline constexpr auto label="Synthetic marker with an allocated label";
struct Trial {
    U i;
    Kind kind;
    bool Initial() const { return (i&1)!=0; }
    bool Reset() const { return (i&6)!=0; }
    bool Replacement() const { return (i&2)!=0; }
    U Seed(U k) const { return (i+11*k)*2654435761u; }
    U Width(U k) const { return 8u<<((i/8+k)%3); }
};
template<class Driver> int Run(int argc,char** argv) {
    U n=argc>1 ? U(std::atoi(argv[1])):256;
    for (U i=0;i<n;++i) {
        Show(i);
        for (U k=0;k<Total;++k) {
            Driver d;
            d.Test({i,Kind(k)});
        }
        std::puts("");
    }
    return 0;
}
} // namespace ownerfree
