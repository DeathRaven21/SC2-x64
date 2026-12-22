#pragma once
#include <cstdint>
#include <cstdio>
#include <initializer_list>
#include <cstdlib>
#include <cstring>

namespace moviexaudio {
using U=std::uint32_t;
inline U trial,mode,channels,queued,pass,slot;
inline bool oversize;
inline U guarded;
inline std::uintptr_t start;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"movie xaudio %u line %d\n",trial,line); std::abort(); }
}
inline void Event(char op) { if (!oversize) std::putchar(op); }
inline U Bits(float f) { U n; std::memcpy(&n,&f,4);return n; }
inline bool Engine() { Event('E');return mode!=0; }
inline bool Initialize(U flags,U processors) {
    Check(!flags && processors==~0u);
    Event('I');
    return mode!=1;
}
inline bool Master(U n,U hz) {
    Check(!n && hz==48000);Event('M');return mode!=2;
}
inline U Channels() { Event('C');return channels; }
inline bool Source(float ratio) { Check(ratio==2.f);Event('V');return mode!=3; }
inline void Matrix(U n,U m,const float* levels) {
    Check(channels==2 && n==6 && m==2);
    Event('m');
    for (U i=0;i<n*m;++i) std::printf("%x,",Bits(levels[i]));
}
inline U Queue() { if (!oversize) std::printf("Q%u",queued);return queued; }
inline void Rate(float ratio) { std::printf("R%x",Bits(ratio)); }
inline U Samples(void* ctx,U n,float* const* p,U frames) {
    Check(n==6 && ctx==&pass && frames==512);
    U actual=(trial+pass)%5==0 ? 0 : (pass%2?512:1+(trial*73+pass*23)%512);
    ++pass;
    if (!oversize) std::printf("S%u",actual);
    for (U i=0;i<n;++i) {
        for (U j=0;j<frames;++j) {
            U value=(i+1)*0x4110149u+pass*0x866235ebu+j*0x153aeu;
            if (!j && i==4) value=0xff800011;
            std::memcpy(&p[i][j],&value,4);
        }
    }
    if (!actual && !oversize) slot=(slot+1)%4;
    return oversize ? 0xffffffffu:actual;
}
inline void Submit(const float* p,U bytes) {
    Check(bytes && bytes<=12288 && bytes%24==0);
    std::uintptr_t current=reinterpret_cast<std::uintptr_t>(p);
    if (!start) start=current;
    Check(current==start+slot*0xc000);
    slot=(slot+1)%4;
    U sum=0;
    for (U i=0;i<bytes/4;++i) sum=sum*33+Bits(p[i]);
    if (oversize) { Check(bytes==12288);++guarded; }
    else std::printf("B%u,%x",bytes,sum);
}

template<class T> int Run(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):1024;
    for (trial=0;trial<n;++trial) {
        mode=trial%21;
        channels=trial&1?2:6;
        pass=0;
        slot=0;
        start=0;
        {
            T player;
            Check(player.Active()==(mode>=3));
            Check(player.Ready()==(mode>=5));
            if (player.Ready()) {
                player.Bind(true);
                player.SetRate(48000);
                player.Start();
                for (U q:{0u,1u,3u,4u,5u}) { queued=q;player.Tick(); }
                player.SetRate(trial%3==0 ? 0 : trial%3==1 ? ~trial:44100);
                queued=1;
                player.Reset();
                player.Tick();
                player.Stop();
                player.Tick();
                player.Start();
                player.Bind(false);
                player.Tick();
                player.Bind(true);
                player.Tick();
            }
        }
        std::puts("");
    }
    return 0;
}
} // namespace moviexaudio
