#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>

namespace userintel {
using U=std::uint32_t;
inline void Check(bool ok,unsigned line=__builtin_LINE()) {
    if (!ok) {
        std::fprintf(stderr,"userintel at %u\n",line);
        std::abort();
    }
}
constexpr U ids[]{0,~0u,0x80000000u,0x2ff00010u,0,0x2ff00010u,0x1000u,0x7fffffffu};
template<class T>
int Run(int argc,char** argv) {
    U count=argc>1 ? U(std::atoi(argv[1])):512;
    U seed=0xa89a70;
    auto next=[&]() { seed=1664525u*seed+1013904223u;return seed>>8; };
    for (U trial=0;trial<count;++trial) {
        T t;
        for (U step=0;step<32;++step) {
            U slot=next()%8;
            switch (next()%5) {
            case 0: t.Show(slot); break;
            case 1:
                if (!t.Find(ids[slot])) t.Show(slot);
                t.Hide(slot);
                break;
            case 2:
                if (!t.Find(ids[slot])) t.Show(slot);
                t.Kill(slot);
                break;
            case 3: t.Track(slot); break;
            case 4: t.Untrack(slot); break;
            }
            U visible=0,hidden=0,links=0;
            for (U i=0;i<8;++i) {
                visible|=t.Find(ids[i])<<(4*i);
                hidden|=t.Hidden(i)<<i;
                links|=t.Links(i)<<(2*i);
            }
            std::printf("%08x %02x %04x %02x %02x\n",visible,hidden,links,t.Killed(),t.Intel());
        }
    }
    return 0;
}
} // namespace userintel
