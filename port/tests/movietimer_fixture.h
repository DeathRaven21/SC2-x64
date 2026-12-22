#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace movietimer {
using U=std::uint32_t;
using Wide=std::uint64_t;
inline U trial,queries;
inline Wide counter;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"movie timer %u line %d\n",trial,line); std::abort(); }
}
inline void Trace(char key,Wide value) { std::printf("%c%llu ",key,(unsigned long long)value); }
inline Wide Frequency() {
    constexpr Wide frequencies[]={1000,11025,10000000,120001,48000,3579545,6000000300};
    return frequencies[trial%7];
}
inline Wide Now() { ++queries; return counter; }
inline void Advance(U step) {
    auto freq=Frequency();
    switch ((trial+step)%9) {
    case 0: counter+=freq/2; break;
    case 1: counter+=freq/2+1; break;
    case 2: counter-=1; break;
    case 3: counter+=freq; break;
    case 4: counter+=freq/3; break;
    case 5: break;
    case 6: counter+=freq/2-1; break;
    default: counter+=(trial*31337+step*4349u)%freq; break;
    }
}
inline void Query(Wide count,Wide frequency) { Trace('t',count); Trace('f',frequency); Trace('q',queries); }
inline void Milli(double value) { Wide bits; std::memcpy(&bits,&value,8); Trace('m',bits); }
template<class T> int Run(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):1024;
    for (trial=0;trial<count;++trial) {
        queries=0;
        counter=(trial%2 ? ~Wide(0)-50 : Wide(223)<<32)+trial*17;
        T timer;
        timer.RawStart();
        Advance(1);
        timer.RawTime();
        Advance(2);
        timer.RawStop();
        Advance(3);
        timer.RawTime();
        timer.RawPrint();
        timer.RawTime();
        timer.RawStart();
        Advance(4);
        timer.RawTime();
        timer.RawClose();
        timer.Pause(1);
        timer.Time();
        timer.Start();
        for (U i=0;i<14;++i) {
            Advance(i);
            if (i==1 || i==2 || i==8) timer.Pause(1);
            if (i==4 || i==9) timer.Pause(trial%2 ? 0 : 2);
            if (i==6 || i==10) timer.Start();
            if (i==12) { timer.Stop(); timer.Time(); timer.Start(); }
            timer.Time();
        }
        timer.Stop();
        timer.Stop();
        timer.Time();
        timer.Start();
        timer.Time();
        std::puts("");
    }
    return 0;
}
} // namespace movietimer
