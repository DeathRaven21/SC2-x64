#pragma once
#include "steamowner_fixture.h"
#include "gamefinder_fixture.h"

namespace steamsearch {
using namespace steamowner;
inline void FriendStep() { std::printf(" friendstep"); }
inline unsigned Count(unsigned flags) { std::printf(" count%u",flags);return 0; }
template<class Host> int Run(int argc,char** argv) {
    U n=argc>1?std::atoi(argv[1]):512;
    const char* const queries[]={"","   ","Tag 2","a,b,c","A,A\t, a","a,,b,",
        ", ,a"," long token-over-15-characters  , a\t ",",,,","a b C","\"abc\",def","\rx\n,y "};
    for (U i=0;i<n;++i) {
        anires::sequence=i;
        steamowner::Trial owner{i};
        gamefinder::Trial search{i};
        std::printf("%u",i);
        {
            Host host(owner,search);
            host.Add("discard,unused");
            host.Clear();
            host.Add(queries[i%12]);
            host.Filter(i);
            host.Begin((i/4)%2?2:0,search.distance(),(i/8)%2,(i/16)%2);
            if (i%6==0) host.Stop();
            host.Pump();
            host.Stop();
            if (i%3) {
                host.Begin(1,1,false,true);
                host.Stop();
                host.Pump();
            }
        }
        std::putchar('\n');
    }
    return 0;
}
} // namespace steamsearch
