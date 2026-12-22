#pragma once
#include "float_fixture.h"
#include <memory>
#include <string>

namespace unitstats {
using U=std::uint32_t;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"unitstats:%d\n",line);std::abort(); }
}
inline void Emit(U value) { std::printf("%x,",value); }
constexpr U maximum=128;
inline std::string Name(U index) {
    // Two different blueprint records deliberately have the same ID.
    return std::string(index%3 ? "short":"long_experimental_unit_")+std::to_string(index==4 ? 1:index);
}
struct Sample {
    U i;
    U Size() const {
        static constexpr U sizes[]{0,1,2,7,13,31,32,33,40,41,42,63,64,88,127,128};
        return sizes[i%16];
    }
    U Key(U j) const {
        U kinds=1+((i/16)%maximum);
        if (i%5==0) return j;
        if (i%5==1) return j/3;
        if (i%5==2) return j%5;
        return (j*j+i*13+7*j)%kinds;
    }
    U Index(U j) const { return (i+j*17)%(j+1); }
    int Count(U j) const { return i%3 ? int((j*3+i)%7)-3:int(j); }
    U Budget() const { return (i/16)%3==0 ? 0:(i/16)%3==1 ? 1:Size(); }
    U Prefix(U j) const { return j==Size() ? 0x20000000u:((j+i)%3)<<20; }
    U Owner(U j) const { return (j+i/7)%3; }
    U Sender() const { return i%3; }
    bool Cheats() const { return i%13!=3; }
    U Selected() const { return (i/11)%9; }
    const char* Command() const {
        static constexpr const char* commands[]={"TrackStats","TrackStats true","TrackStats false",
            "TrackStats reset","TrackStats True","trackstats true extra","TrackStats RESET",
            "TrackStats 1","TrackStats true; TrackStats reset","TrackStats false; TrackStats true"};
        return commands[i%10];
    }
};
template<class Driver> int Cases(int argc,char** argv) {
    U n=argc>1 ? U(std::atoi(argv[1])):512;
    Driver d;
    for (U i=0;i<n;++i) {
        d.Run(Sample{i});
        d.Sort(Sample{i});
        std::puts("");
    }
    d.Limits();
    return 0;
}
} // namespace unitstats
