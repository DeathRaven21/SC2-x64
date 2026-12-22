#pragma once
#include <cstdint>
#include <cstring>
#include <cstdio>
#include <cstdlib>
#include <initializer_list>

namespace usertime {
using U=std::uint32_t;
constexpr U seed=0x51cfb728;
inline U Bits(float value) {
    U bits;
    std::memcpy(&bits,&value,sizeof bits);
    return bits;
}
inline void Check(bool ok,U line=__builtin_LINE()) {
    if (!ok) {
        std::fprintf(stderr,"user clock check at %u\n",line);
        std::abort();
    }
}
struct Time {
    U i;
    int Tick() const {
        return i%7==0 ? int(i*17653841u) : int(i*1013u%4000)-15;
    }
    float Fraction() const {
        constexpr float values[]{0,1,0.5f,1.000001f,-0.1f,0.999999f,0.02f};
        return i%2 ? float(i%101)*.01f : values[(i/2)%7];
    }
    // Both hosts start with a counter ahead of all physical samples.
    // The timer's backwards-counter path then advances it by one per read.
    std::int64_t Last() const { return 0x2000000000000000LL+std::int64_t(i)*0x451983; }
};

constexpr const char* probe=R"lua(
game=GameTime()
tick=GameTick()
first=CurrentTime()
second=CurrentTime()
a=Random()
b=Random(10)
c=Random(-23,27)
d=Random(0)
e=Random(19,2)
f=Random('-2.9','8')
g=Random(16,16)
h=Random(1,2,3,4)
j=Random()
)lua";

template<class Host> int Run(int argc,char** argv) {
    Host host;
    U n=argc>1 ? U(std::atoi(argv[1])) : 2048;
    for (U i=0;i<n;++i) {
        host.Sample(Time{i});
        for (const char* name:{"game","tick","first","second","a","b","c","d","e","f","g","h","j"})
            std::printf(" %08x",host.Read(name));
        std::putchar('\n');
    }
    return 0;
}
} // namespace usertime
