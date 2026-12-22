#pragma once
#include "customaioptions_fixture.h"
namespace frontargs {
using namespace customaioptions;
inline void State(const std::string& a,const std::string& b,const std::string& c,
                  unsigned x,unsigned y,unsigned z,unsigned w,unsigned value) {
    Text(a);Text(b);Text(c);
    std::printf(" %u%u%u%u#%u",x,y,z,w,value);
}
template<class T> int Run(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):512;
    for (U i=0;i<count;++i) {
        T item;
        std::printf("%u",i);
        item.Dump();
        item.Assign(i,Item(i),Item(i+2),Item(i+4));
        item.Dump();
        std::puts("");
    }
    return 0;
}
} // namespace frontargs