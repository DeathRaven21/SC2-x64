#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace moviedummy {
using U=std::uint32_t;
inline U trial,mode,now,calls;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"dummy movie %u line %d\n",trial,line); std::abort(); }
}
inline U Clock() { return now; }
inline U Samples(void* ctx,U channels,float* const* planes,U n) {
    Check(ctx==&calls && channels==6 && n<=4096 && n%128==0);
    ++calls;
    std::printf("%u ",n);
    for (U j=0;j<6;++j) {
        Check(planes[j][0]==float((calls-1)*(j+1)));
        planes[j][0]=float(calls*(j+1));
        if (n) planes[j][n-1]=float(j);
    }
    return n/2;
}

template<class T> int Run(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):1024;
    for (trial=0;trial<n;++trial) {
        mode=trial%29;
        now=trial%2 ? ~U(5) : trial*6854329u;
        calls=0;
        T player;
        Check(player.Ready()==(mode>2));
        if (player.Ready()) {
            player.Bind(true);
            player.Start();
            auto tick=[&](U dt){ now+=dt; player.Tick(); };
            tick(0); tick(2); tick(4); tick(11);
            player.SetRate(trial%8==2 ? ~trial:trial%7 ? 44100:0);
            tick(1); tick(17);
            player.Stop();
            tick(8);
            player.Start();
            tick(9);
            player.Reset();
            tick(1);
            player.Bind(false);
            tick(1);
            player.Bind(true);
            tick(2);
            tick(5000);
            for (U i=0;i<7;++i) tick((trial*7573+i)%15);
        }
        std::printf("=%u\n",calls);
    }
    return 0;
}
} // namespace moviedummy
