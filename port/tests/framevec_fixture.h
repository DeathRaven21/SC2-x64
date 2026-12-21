#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace framevec {
using U=std::uint32_t;
inline void Check(bool b) { if (!b) std::abort(); }
inline void Print(U x) { std::printf(" %x",x); }
inline void Print(float x) {
    U word;
    std::memcpy(&word,&x,4);
    Print(word);
}
inline void Seed(float& f,U id) {
    U bits=(id&0x803fffff)|0x7f800001;
    std::memcpy(&f,&bits,4);
}
struct Case {
    U id,old,index,source;
    bool append,alias;
};
template<class T> int Run(int argc,char** argv) {
    U trials=argc>1 ? U(std::atoi(argv[1])):512;
    U state=0x72173;
    for (U i=0;i<trials;++i) {
        T v;
        std::printf("%u",i);
        for (U n=0;n<8+i%24;++n) {
            state=state*1664525+1013904223;
            bool append=(state&3)==0;
            U index=append || (state&8) ? n : (state>>10)%(n+1);
            Case c{state,n,index,n ? (state>>19)%n:0,append,n!=0 && bool(state&16)};
            v.Add(c);
        }
        v.Dump();
        std::puts("");
    }
    return 0;
}
} // namespace framevec
