#pragma once
#include "float_fixture.h"
#include "../include/gpg/Geometry.h"
#include <vector>

namespace addbeam {
using U=std::uint32_t;
using Vec=gpg::Vector3;
using Args=std::vector<const char*>;
constexpr auto name="AddBeam";
inline void Require(bool ok) { if (!ok) std::abort(); }
inline void Output(unsigned sim,const U* fields,const char* texture,const U* tail) {
    std::printf("%u ",sim);
    for (int i=0;i<12;++i) std::printf("%08x",fields[i]);
    std::printf(" [%s] ",texture);
    for (int i=0;i<8;++i) std::printf("%08x",tail[i]);
}
inline Args Arguments(unsigned i) {
    switch (i%10) {
    case 0: return {name};
    case 1: return {name,"width","-0.0","lifetime","13.5"};
    case 2: return {name,"width","25","texture","beam"};
    case 3: return {name,"texture","/textures/particles/beam_blue_01.dds","width","3.25","lifetime","7"};
    case 4: return {name,"Width","4","TEXTURE","skip","Lifetime","1"};
    case 5: return {name,"lifetime","-9.125","width","3","width","2.25"};
    case 6: return {name,"texture","width","-4","lifetime","n/a"};
    case 7: return {name,"other","word","width","23junk","lifetime","7.3e3"};
    case 8: return {name,"texture","abcdefghijklmnop","texture","xyz"};
    default: return {name,"width","lifetime","1.25","texture",""};
    }
}
template<class T> int Run(int argc,char** argv) {
    U n=argc>1 ? U(std::atoi(argv[1])):512;
    floats::Random r{0x738b90};
    T t;
    for (U i=0;i<n;++i) {
        Vec origin{r.Value(),r.Value(),r.Value()},end{r.Value(),r.Value(),r.Value()};
        if (!(i%31)) origin={-0.f,0.f,floats::FromBits(0x7f800055)};
        if (!(i%37)) end={-1,-1,-1};
        std::printf("%u ",i);
        t.Execute(i%2,Arguments(i+1),origin);
        std::printf("|");
        t.Execute((i/2)%2,Arguments(i),end);
        std::puts("");
    }
    return 0;
}
} // namespace addbeam
