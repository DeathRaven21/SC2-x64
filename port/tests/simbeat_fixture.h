#pragma once
#include "float_fixture.h"
#include <algorithm>
#include <initializer_list>

namespace simbeat {
using U=std::uint32_t;
constexpr U units=6,maximum=92;
inline void Check(bool ok) { if (!ok) std::abort(); }
inline void Show(U value) { std::printf("%x,",value); }
struct Trial {
    U index,beat,tick,armies,flags,state,dead,retire,changed,destroyed,offset,listen,period;
    U ids[maximum],order[maximum];
    explicit Trial(U i) {
        floats::Random r{0x87d830+i};
        index=i;beat=i%3 ? r.Next()%104 : i*50;
        tick=i%13 ? r.Next()%5000 : 0x7ffffffe;
        armies=1+i%4;flags=r.Next();state=i%11;
        dead=r.Next();retire=r.Next();
        changed=i%7 ? r.Next()%(maximum+1) : maximum;
        destroyed=i%5 ? r.Next()%77 : 0;
        offset=r.Next()%80;listen=i%4;
        period=i%5 ? i%8+1:50;
        for (U j=0;j<maximum;++j) {
            ids[j]=j<units ? 0x01000000+j*2 : ((j>=maximum-8?0xf0000000u:0x20000000u)+j);
            order[j]=j;
            std::swap(order[j],order[r.Next()%(j+1)]);
        }
    }
    bool Stopped() const { return !(flags&7); }
    bool Paused() const { return flags&8; }
    bool Single() const { return flags&16; }
    bool AI() const { return flags&32; }
};
inline constexpr U stages[]{0x958,0x96c,0x980,0x994};
inline void RecordFlags(U tick,U state,bool complete,bool done,bool once) {
    Show(tick);Show(state);Show(complete);Show(done);Show(once);
}
template<class System> int Cases(int argc,char** argv) {
    U cases=argc>1 ? unsigned(std::atoi(argv[1])):1024;
    for (U i=0;i<cases;++i) {
        Trial v(i);
        // A session can close before the next beat drains the queue.
        if (i%4==1) {
            System pending(v);
            pending.TraceHeap();
        }
        System world(v);
        for (U step:{0u,1u,3u,~0u}) {
            std::putchar('|');
            world.Advance(step);
            world.Trace();
        }
        std::putchar('\n');
    }
    return 0;
}
} // namespace simbeat
