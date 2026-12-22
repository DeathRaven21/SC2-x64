#pragma once
#include "gamefinder_fixture.h"

namespace steamqueue {
using gamefinder::Id;
using gamefinder::U;
using gamefinder::Wide;
using gamefinder::Check;
struct Trial {
    U i;
    bool echo;
    Id Value(U j) const { return Id(gsmreceive::Bits(i,j))<<32|gsmreceive::Bits(j,i); }
    void Notify(char type,Id lobby,Id data,U pending) const {
        std::printf(" %c%llx.%llx.%u",type,Wide(lobby),Wide(data),pending);
    }
};
template<class Host> int Run(int argc,char** argv) {
    U n=argc>1?std::atoi(argv[1]):512;
    for (U i=0;i<n;++i) {
        anires::sequence=i;
        Trial t{i,(i%3)!=0};
        std::printf("%u",i);
        Host host(t);
        host.Dispatch();
        for (U batch=0;batch<2;++batch) {
            U count=(batch?3+i%8:i%135);
            for (U j=0;j<count;++j) {
                auto first=t.Value(j),second=t.Value(j^27);
                U type=U(first)%4;
                if (!type) host.Launch(first);
                if (type==1) host.Accept(first,second);
                if (type==2) host.Enter(first,U(second)%4,first&0x100);
                if (type==3) host.Create(first,U(second),first&0x200);
            }
            host.CheckQueue(count);
            host.Dispatch();
            host.CheckQueue(0);
        }
        std::putchar('\n');
    }
    return 0;
}
} // namespace steamqueue
