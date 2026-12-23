#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>

namespace resolution {
using U=std::uint32_t;
inline void Check(bool ok) { if (!ok) std::abort(); }
inline std::string Input(U n) {
    static const char* samples[]{
        "","1920,1080,60","1366,768","640,,480,59",",,,","0,0,0","-8,12,-4","a,900,error",
        "1,2,3,4","1.5,2.7,3.4","8x8(144)"," , , ","0x400,0x300,0x3c","+++4,3,60hz",
        ",,,1080,720,,,59,,","  1380 , +765,72 \n","1024,768,0",",0,-1,1,","000000000000000000001,2,3"};
    if (n%25<19) return samples[n%25];
    return std::to_string(n*17%8000)+","+std::to_string(n*23%4000)+","+std::to_string(n*13%240);
}

template<class Type>
int Run(int argc,char** argv) {
    int count=argc>1?std::atoi(argv[1]):64;
    for (int i=0;i<count;++i) {
        U n=U(i)*2654435761u;
        auto s=Input(n);
        Type parsed(s),explicitMode(n,n*17,n*13);
        parsed.Print();
        explicitMode.Print();
        explicitMode.Parse(s);
        explicitMode.Print();
        parsed.Parse(Input(n+3));
        parsed.Print();
        Type::Release(n);
        std::putchar('\n');
    }
    return 0;
}
} // namespace resolution
