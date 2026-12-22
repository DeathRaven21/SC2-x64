#pragma once
#include "asyncnetwork_fixture.h"

namespace steammonitor {
using asyncnetwork::U;
using asyncnetwork::Check;
using Id=std::uint64_t;
struct Trial {
    U value,tick=0;
    bool connected=false;
    explicit Trial(U i):value(i),connected(i&1) {}
    U Count() const { return value%16; }
    void Step() {
        Check(++tick<=Count());
        if (gsmreceive::Bits(value,tick)%13==5) connected=!connected;
        std::printf(" tick%u.%u",tick,unsigned(connected));
    }
    bool Init() {
        bool ok=gsmreceive::Bits(value,tick+19)%4!=0;
        std::printf(" init%u",unsigned(ok));
        return ok;
    }
    Id User() {
        Id id=Id(gsmreceive::Bits(value,tick+3))<<32;
        if (gsmreceive::Bits(value,tick+7)%3) id|=gsmreceive::Bits(value,tick+9);
        std::printf(" user%llx",static_cast<unsigned long long>(id));
        return id;
    }
    void Change(bool next) {
        Check(next!=connected);
        std::printf(" set%u",unsigned(next));
        connected=next;
    }
};
template<class Host> int Run(int argc,char** argv) {
    U n=argc>1?std::atoi(argv[1]):512;
    for (U i=0;i<n;++i) {
        anires::sequence=i;
        std::printf("%u",i);
        Trial t{i};
        {
            Host host(t);
            host.Start();
            if (t.Count()) host.Pump();
        }
        Check(t.tick==t.Count());
        std::printf(" end%u\n",unsigned(t.connected));
    }
    return 0;
}
} // namespace steammonitor
