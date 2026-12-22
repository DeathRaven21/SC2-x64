#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace browsergames {
using U=unsigned;
using Id=std::uint64_t;
inline U trial,calls;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"browser records %u %d\n",trial,line);std::abort(); }
}
inline Id Key(U i) {
    const U high[]{0,1,0x7fffffff,0x80000000,0xffffffff};
    return Id(high[i/5])<<32|high[i%5];
}
inline std::int64_t Now() {
    return std::int64_t((Id(trial*0xd86ccea1)<<32)|U(++calls*0xad983269));
}
inline void Value(Id key,Id ticks,Id copy,Id embedded,bool locked,bool flag,U players,U options,U size) {
    std::printf(" %llx:%llx.%d%d.%x.%x.%x",static_cast<unsigned long long>(key),
                static_cast<unsigned long long>(ticks),locked,flag,players,options,size);
    Check(key==copy && key==embedded && locked==flag);
}
inline void State(U size,bool changed,U filter,U status,U reason) {
    std::printf(" [%u.%d.%u.%u.%x]",size,changed,filter,status,reason);
}
template<class Probe> int Run(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):128;
    for (trial=0;trial<count;++trial) {
        std::printf("%u",trial);
        calls=0;
        Probe probe;
        probe.Show(false);
        probe.Join(false,trial*0xf234567);
        probe.Show(true);
        probe.Join(true,0);
        for (U tab=0;tab<2;++tab) {
            for (U i=0;i<25;++i) {
                Id key=Key((i*7+trial+3*tab)%25);
                U seq=trial*101+31*tab+i;
                if ((i+trial)%4==0) probe.Lookup(tab,key);
                probe.Receive(tab,key,seq);
                if ((i+trial)%5==1) probe.Receive(tab,key,seq+1);
                if (i%3==2) probe.Lookup(tab,key);
            }
            probe.Show(tab);
            probe.Erase(tab,trial%7,18+trial%8);
            probe.Show(tab);
        }
        Check(calls>50);
        std::printf(" %u\n",calls);
    }
    return 0;
}
} // namespace browsergames