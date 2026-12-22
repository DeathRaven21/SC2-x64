#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <initializer_list>

namespace navregistry {
using U=std::uint32_t;
constexpr U types=4,limit=24;
inline void Out(U u) { std::printf("%x,",u); }
inline void Check(bool value,U line=__builtin_LINE()) {
    if (!value) { std::fprintf(stderr,"failed line %u\n",line);std::abort(); }
}
struct Trial {
    U n,data[limit]{},at[limit]{},alias[limit]{};
    explicit Trial(U i) : n(i%limit) {
        U seed=i*7919u+0xb43e80;
        auto next=[&]{seed=seed*1664525u+1013904223u;return seed>>8;};
        for (U j=0;j<n;++j) {
            data[j]=next()%(types+1);
            at[j]=i%3?next()%(j+1):j;
            alias[j]=j && next()%3==0 ? next()%j:j;
        }
    }
};
template<class T> int Run(int argc,char** argv) {
    U cases=argc>1?std::atoi(argv[1]):2048;
    for (U i=0;i<cases;++i) {
        Trial d(i);
        std::printf("%u ",i);
        T t;
        t.Table(d);
        t.List(d);
        t.Buffer(d,false);
        t.Buffer(d,true);
        t.Release();
        std::putchar('\n');
    }
    T::Limits();
    return 0;
}
} // namespace navregistry
