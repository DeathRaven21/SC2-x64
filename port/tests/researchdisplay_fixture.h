#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>

namespace researchdisplay {
using U=std::uint32_t;
constexpr unsigned ids[]{6,7,6,6,9,0xffffffffu};
constexpr bool buttons[]{false,true,true,true,false,true};
inline void Draw(int k) { std::printf("node:%d ",k); }
inline void State(const std::string& value,bool pending) {
    std::printf("[%s] %d ",value.c_str(),pending);
}
template<class T> int Run(int argc,char** argv) {
    int n=argc>1?std::atoi(argv[1]):256;
    for (int i=0;i<n;++i) {
        T t(i);
        std::printf("%d ",i);
        t.Label(-0.f);
        t.Label(float(i%145-7)+.75f);
        t.Label(i&1?99.9f:100.f);
        t.Label(.5f);
        for (unsigned k:{6u,7u,9u,0xffffffffu,1u}) t.Change(k,float((i*23+k)%125)+.625f);
        std::puts("");
    }
    return 0;
}
} // namespace researchdisplay
