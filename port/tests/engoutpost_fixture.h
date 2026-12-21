#pragma once
#include "skirmidle_fixture.h"

namespace outpost {
using skirmres::U;
using skirmres::Value;
struct Case : skirmidle::Trial {
    U Count() const { return i%5; }
    bool Active() const { return (i/5)%5!=1; }
    bool Needs() const { return (i/7)%4!=1; }
    U Limit() const { return 1+(i/2)%4; }
    bool Home(U index) const { return i&(1u<<index); }
    bool Dead(U index) const { return (i+index)%11==5; }
    bool Removed(U index) const { return (i+index)%23==12; }
};
template<class F>
int Run(int argc,char** argv) {
    U count=argc>1 ? U(std::atoi(argv[1])):256;
    for (U i=0;i<count;++i) {
        Case t{{i}};
        F trial(t);
        trial.Start(t);
        trial.Dump();
        trial.Step();
        trial.Step();
        trial.Dump();
        trial.Finish();
        std::puts("");
    }
    return 0;
}
} // namespace outpost
