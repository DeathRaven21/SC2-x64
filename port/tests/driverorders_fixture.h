#pragma once
#include "client_fixture.h"

namespace driverorders {
using clients::U;
using clients::Check;
struct Sample {
    U index,kind,id,unit,amount,beat;
    bool clear,immediate;
    std::int64_t now,epoch,pending;
    const char* name;
    const char* value;
    const char* script;
    float pose[7]{};
    U cells[3]{};
    unsigned count=0;
    explicit Sample(U i) : index(i),kind(i%25),id(3+i),unit(20+i%127),amount(1+i%9),
        beat(i*7919u),clear((i&1)!=0),immediate((i&2)!=0) {
        now=0x300000000LL+10007*i;
        epoch=now-(i%7 ? 0x100000000LL+i:0);
        pending=i%3 ? 0:0x23456789abcdefLL;
        name=clear?"short":"a longer string with spaces and digits 123";
        value=immediate ? "false":"true";
        script=i%2 ? "v={12,44,true,3.5}":"v='command payload'";
        pose[0]=1;
        pose[4]=float(i%89)+.25f;pose[5]=float(i%7)-.5f;pose[6]=float(i%41)+.75f;
        count=i%4;
        for (U j=0;j<count;++j) cells[j]=(i+j)%64u|(((i+2*j)%128u)<<16);
    }
};
inline U signals;
inline void Status(const Sample& s,U beat,std::int64_t pending) {
    Check(s.beat==beat && pending==(s.pending?s.pending:s.now-s.epoch));
    std::printf(" #%u %u %u %u %u\n",s.kind,beat,U(pending),U(std::uint64_t(pending)>>32),signals);
}
template<class Driver> int Run(int argc,char** argv) {
    Driver d;
    int n=argc>1?std::atoi(argv[1]):512;
    for (int i=0;i<n;++i) {
        Sample s{U(i)};
        U old=signals;
        d.Submit(s);
        Check(signals==old+U(!s.pending));
    }
    return 0;
}
} // namespace driverorders
