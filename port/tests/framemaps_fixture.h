#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>

namespace framemaps {
using U=std::uint32_t;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"framemaps %d\n",line); std::abort(); }
}
inline void Show(U value) { std::printf("%x ",value); }
struct Trial {
    U i;
    U ScoreCount() const { return i%25; }
    U ArmyCount() const { return (i/2)%10; }
    U Technologies(U army) const { return (i+army*7)%8; }
    U Key(U j) const { return (j*7+i)%13-6; }
    std::string Name(U j) const { return std::string((j*13+i)%41,char('a'+j%25))+std::to_string(j); }
    U First() const { return (i/3)%(ArmyCount()+1); }
    U End() const { return First()+i%(ArmyCount()-First()+1); }
};
template<class Driver> int Cases(int argc,char** argv) {
    U n=argc>1 ? U(std::atoi(argv[1])):512;
    for (U i=0;i<n;++i) {
        Trial q{i};
        Driver::Scores(q);
        Driver::Research(q);
        std::puts("");
    }
    return 0;
}
} // namespace framemaps
