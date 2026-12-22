#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace duration {
using U=std::uint32_t;
inline U trial,remaining;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"movie duration %u line %d\n",trial,line); std::abort(); }
}
inline void Mark(char op) { std::putchar(op); }
inline U Tracks() { return trial%7?1:0; }
inline U Rate() { return trial%4==1?23976:trial%4==2?59940:trial%4==3?30000:4294901761u; }
inline U Frames() { return trial%2?trial*73+1:~(trial*7); }
inline const char* Resolve(const char* name) {
    std::printf("[%s]",name);
    return trial%5?"inside.usm":"";
}
inline void Stop() { remaining=trial%5; Mark('S'); }
inline unsigned Status() { Mark('Q');return remaining?2:0; }
inline void Pump() { Mark('P'); }
inline void Decode() { Check(remaining); --remaining; Mark('D'); }
inline void Header() { Mark('H'); }
inline void Open(const char* name) { Check(!std::strcmp(name,"inside.usm")); Mark('O'); }
inline void Release() { Mark('X'); }

template<class T> int Run(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):512;
    T host;
    for (trial=0;trial<n;++trial) {
        host.Enable(trial%13!=4);
        auto script=trial%3==1 ? "result=GetMovieDuration('clip.sfd')" :
            trial%3==2 ? "result=GetMovieDuration('intro',false)" :
            "result=GetMovieDuration(71)";
        float seconds=host.Run(script);
        U bits;
        std::memcpy(&bits,&seconds,sizeof bits);
        std::printf(" %08x\n",bits);
    }
    return 0;
}
} // namespace duration
