#pragma once
#include "wldtextures_fixture.h"
namespace scenetextures {
using namespace wldtextures;
inline U loads;
inline U Loaded(const char* path) {
    std::printf("{%s}",path);
    return (loads++*5+trial)%13;
}
inline void Notify(U n,U retained,U pending) {
    std::printf("W%u:%u:%u ",n,retained,pending);
}
inline void State(U names,U widgets,U handles,U sheets) {
    std::printf("|%u/%u/%u/%u ",names,widgets,handles,sheets);
}

template<class Backend> int Exercise(int argc,char** argv) {
    U n=argc>1?std::atoi(argv[1]):1024;
    Backend ui;
    for (trial=0;trial<n;++trial) {
        requests=clockTick=loads=0;
        ui.Begin();
        auto names=Paths((trial*19)%59);
        for (U j=0;j<names.size();++j) ui.Queue(names[j],(j*7+trial)%13,j%7==0);
        ui.Queue("",trial%13,false);
        ui.Report();
        ui.Load("");
        ui.Load("extra.dds");
        ui.Preload();
        if (trial%3==2) ui.Preload();
        ui.Report();
        while (!ui.Ready()) {
            Advance(33);
            ui.Tick();
        }
        if (trial%7==3) {
            ui.Clear();
            ui.Report();
        }
        ui.Finalize();
        ui.Report();
        ui.Release();
        ui.Report();
        Require(ui.Ready());
        std::puts("");
    }
    return 0;
}
} // namespace scenetextures
