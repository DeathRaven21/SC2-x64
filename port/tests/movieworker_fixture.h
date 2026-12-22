#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>

namespace worker {
using U=std::uint32_t;
inline U trial,pass,steps,sleeps;
inline bool active;
inline bool Fail() { return (trial+pass*13)%11==3; }
inline bool NullSource() { return (trial*3+pass)%17==0; }
inline U StopAt() { return NullSource()?0:((trial+5)*19+pass)%9; }
inline U DrainAt() { return ((trial+8)*5+pass*9)%13; }
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"movie worker %u/%u line %d\n",trial,pass,line); std::abort(); }
}
inline void Trace(char op,int value) { std::printf("%c%d ",op,value); }
inline bool Begin(U stack) {
    Check(!active);
    Trace('B',stack);
    return active=!Fail();
}
inline bool SetPriority(int value) { Trace('P',value); return trial%7!=0; }
inline void Resume() { Trace('R',active); }
inline void SleepFor(U ms) { Check(active && ms==1 && ++sleeps<20); Trace('Y',sleeps); }
inline void Closed() { Check(!active); Trace('C',int(pass)); }

template<class T> int Decode(T& owner) {
    Check(active && owner.Running() && !NullSource());
    Trace('D',++steps);
    if (steps==StopAt()) owner.Stop();
    return steps<DrainAt() ? (trial%2 ? -1 : 1) : 0;
}

template<class T> int Run(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):1024;
    for (trial=0;trial<count;++trial) {
        T instance;
        for (pass=0;pass<1+trial%5;++pass) {
            steps=sleeps=0;
            bool started=instance.Start(NullSource(),pass%2 ? 3 : 5);
            Trace('S',started);
            Check(started==!Fail());
            if (started) {
                Check(instance.Active());
                if (!StopAt()) instance.Stop();
                instance.Run();
                active=false;
                Check(!instance.Active() && !instance.Running());
                Trace('I',int(instance.Iterations()));
            }
        }
        instance.Close();
        std::puts("");
    }
    return 0;
}
} // namespace worker
