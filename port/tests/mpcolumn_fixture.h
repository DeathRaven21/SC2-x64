#pragma once
#include "mainmenu_fixture.h"
#include <array>

namespace mpcolumn {
using mainmenu::U;
using mainmenu::Check;
constexpr U count=145;
struct Trial {
    U i;
    U Rows() const { return i%count; }
    U Budget() const { return i%3==1?0:Rows(); }
    std::string Value(U j) const {
        auto v=(j*917u+i*372177u+j*j*617u)^(i*573437u);
        switch ((i/count)%6) {
        case 0:return std::to_string(int(v%7)-4);
        case 1:return " +"+std::to_string(j)+" wins";
        case 2:return std::to_string(-int(j));
        case 3:return std::to_string(int(v%300023u)-91234)+" invalid suffix";
        case 4:return j%2?"-0":"0";
        default:return j%3?std::string("not a score"):std::to_string(j);
        }
    }
};
template<class F>
int Run(int argc,char** argv,F play) {
    U n=argc>1?U(std::atoi(argv[1])):256;
    for (U i=0;i<n;++i) {
        std::printf("%u",i);
        play(Trial{i});
        std::puts("");
    }
    return 0;
}
} // namespace mpcolumn
