#include "navigation_agent.h"
#include "../navspeed_fixture.h"

namespace navspeed {
using namespace nav32;
struct Original {
    void Table(const Trial& d) {
        U map[5]{},m=P(map),end=0,cur=0;
        Call(0xb401f0,{m});
        Call(0xb40230,{P(&end),m});
        for (U i=0;i<d.n;++i) {
            U key=P(d.speed+i);
            Call(0xb40240,{P(&cur),0,0,0,m,key});
            if (cur!=Call(0xb40920,{0,0,0,0,m,key})) std::abort();
            Out(Call(0xb409e0,{P(&cur),0,P(&end)}));
            Call(0xb40280,{m},{P(&cur),key,P(d.initial+i)});
            Out(Read(cur));Out(Read(cur+4));
        }
        Out(map[0]);
        Call(0xb40220,{P(&cur),m});
        U last=end;
        while (Call(0xb403c0,{P(&cur),0,P(&end)})) {
            Call(0xb40380,{P(&last)},{cur});
            U key=Call(0xb403d0,{P(&last)});
            U value=Call(0xb40390,{P(&cur)});
            if (value!=Call(0xb403a0,{P(&cur)})) std::abort();
            Out(Read(key));Out(Read(value));
            Call(0xb403b0,{0,0,P(&cur)});
        }
        for (U i=0;i<map[0];++i) {
            Out(Read(last));
            Call(0xb40970,{0,0,P(&last)});
        }
        if (last!=end) std::abort();
        Call(0xb40210,{0,0,0,0,m});
        if (map[0] || map[2]) std::abort();
    }
    void Group(const Trial& d) {
        U group[0xb0/4]{},slots[maxEntries+1][16]{},agents[maxEntries][0xc8/4]{};
        U params[maxEntries][5]{};
        group[0x84/4]=P(slots);slots[0][14]=d.n?1:0;
        group[0x30/4]=floats::Bits(17.5f);Byte(P(group)+10)=0x31;
        for (U i=0;i<d.n;++i) {
            slots[i+1][0]=P(agents[i]);slots[i+1][14]=i+1==d.n?0:i+2;
            agents[i][2]=P(params[i]);params[i][4]=d.speed[i];
        }
        Call(0xb3dc50,{},{P(group)});
        Out(group[0x30/4]);Out(Byte(P(group)+10));
    }
};
} // namespace navspeed
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return navspeed::Run<navspeed::Original>(argc,argv);
}
