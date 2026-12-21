#pragma once
#include "guardtarget_fixture.h"

namespace escort {
using guard::Check;
using guard::U;
using guard::Show;
using guard::Vec;
using guard::Bits;
using guard::Data;

inline void GoalWords(const void* goal) {
    U data[9];
    std::memcpy(data,goal,sizeof data);
    for (auto v:data) Show(v);
}

template<class Runner> int Cases(int argc,char** argv) {
    Runner::Init();
    int n=argc>1?std::atoi(argv[1]):4096;
    for (int i=0;i<n;++i) {
        std::printf("%d",i);
        Data d(i);
        Runner r(d);
        r.Snapshot(d.margin);
        r.Move();
        r.Move();
        r.Step(i);
        r.Begin();
        r.Retarget(!d.point);
        r.Snapshot(3);
        r.Destroy();
        std::puts("");
    }
    Runner::Finish();
    return 0;
}
} // namespace escort
