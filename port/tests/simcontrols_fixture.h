#pragma once
#include "float_fixture.h"
#include <cstring>

namespace simcontrols {
using U=std::uint32_t;
inline void Check(bool ok) { if (!ok) std::abort(); }
inline void Show(U v) { std::printf("%x,",v); }
struct Sample {
    U kind,source,players,paused,step,beat,tick,bt,state,challenger,target,rounds,enabled;
    U id[5],mask[4],pauses[5],local[4],remote[4],accept,army,owner;
    explicit Sample(U i) {
        floats::Random r{0x87b7f0+i};
        kind=i%10;players=1+r.Next()%5;source=r.Next()%(players+1);
        beat=i%7?r.Next():i%3;tick=r.Next();
        paused=(r.Next()%2)?~0u:(r.Next()%2?source:r.Next()%players);step=r.Next()%4==0;
        static const U ages[]{0,1,2,127,128,129,256,0xffffffff,0x80000000u};
        bt=beat-ages[r.Next()%9];
        for (U j=0;j<5;++j) {
            id[j]=i%3 ? (r.Next()%7+4) : j;
            pauses[j]=r.Next()%6-2;
        }
        for (auto& x:mask) x=r.Next()&31;
        for (U j=0;j<4;++j) remote[j]=local[j]=r.Next();
        if (r.Next()%3) remote[r.Next()%4]^=1;
        state=r.Next()%8;
        if (kind==5 && r.Next()%2) state=0;
        if (kind==6 && r.Next()%3) state=5;
        challenger=r.Next()%3?r.Next()%4:0xff;
        target=r.Next()%3 && source<players?id[source]:r.Next()%5;
        if (kind==5 && source<players && r.Next()%2) challenger=id[source];
        rounds=r.Next()%4;enabled=r.Next()%4!=0;accept=r.Next()%2;
        army=r.Next()%6;owner=r.Next()%3?source:r.Next()%5;
    }
};
template<class Engine> int Run(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):4096;
    for (U i=0;i<n;++i) {
        Sample s(i);
        Engine test(s);
        test.Fire(s);
        test.Report(s);
        std::putchar('\n');
    }
    return 0;
}
} // namespace simcontrols
