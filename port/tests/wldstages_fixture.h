#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace wldstages {
using U=unsigned;
inline void Check(bool ok,U line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"wldstages:%u\n",line); std::abort(); }
}
inline U trial,stage,step,checks;
inline bool timedOut;
inline void Log(char tag) { std::printf("%c%u ",tag,stage); }
inline bool MauiReady() { Log('m');return step>(trial/3)%4; }
inline bool SheetsReady() { return step>(trial/5)%5; }
inline bool EveryoneReady() { Log('?');return checks++>=trial%7; }
inline bool Timeout() { Log('!');return timedOut; }
inline void Show() { Log('+'); }
inline void Hide() { Log('-'); }

template<class Host> int Run(int argc,char** argv) {
    U n=argc>1?std::atoi(argv[1]):512;
    for (trial=0;trial<n;++trial) {
        Host ui;
        checks=0;
        step=0;
        stage=trial%11==3?7:5;
        ui.Begin(trial&1,stage);
        for (U i=0;stage<11;++i) {
            Check(i<30);
            bool exit=stage==10 && trial%13==0;
            timedOut=(trial+step)%4!=2;
            bool available=stage==5 || trial%9!=4;
            U prior=stage;
            bool again=ui.Advance(available,exit);
            stage=ui.Phase();
            std::printf("%u.%d/%u ",stage,again,ui.Pending());
            if (stage!=prior) step=0;
            else ++step;
        }
        Check(stage==11 || stage==13);
        timedOut=true;
        ui.CheckTimeouts(true);
        ui.CheckTimeouts(true);
        ui.CheckTimeouts(false);
        timedOut=false;
        ui.CheckTimeouts(true);
        std::puts("");
    }
    return 0;
}
} // namespace wldstages
