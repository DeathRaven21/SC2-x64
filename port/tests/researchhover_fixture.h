#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>

namespace researchhover {
using U=std::uint32_t;
constexpr const char* names[]={"UEL123","CH_Research_An_Upgrade","missing","over_UEL123",
    "over_CH_Research_An_Upgrade","Over_UEL123","over","over_","child","grandchild"};
inline void Focused(unsigned i) { std::printf("focus%u ",i); }
inline void Hidden() { std::printf("hide "); }
template<class T> int Run(int argc,char** argv) {
    int n=argc>1?std::atoi(argv[1]):256;
    for (int i=0;i<n;++i) {
        std::printf("%d ",i);
        T t(i);
        t.State();
        t.Select(i%3);
        t.State();
        t.Clear(i/3%4);
        t.State();
        t.Select(i/3%3);
        t.State();
        std::printf("%d ",t.Hide(i&8));
        t.State();
        t.Select(1);
        t.Clear(0);
        t.State();
        t.Hide(false);
        t.State();
        std::puts("");
    }
    return 0;
}
} // namespace researchhover
