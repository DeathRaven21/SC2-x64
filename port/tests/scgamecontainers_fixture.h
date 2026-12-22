#pragma once
#include "gsmplayer_fixture.h"
#include <algorithm>

namespace scgamecontainers {
using gsmplayer::Check;
using gsmplayer::U;
using Byte=unsigned char;
struct Trial {
    U i;
    U Size() const { return (1u<<(i%6))-1; }
    U Key(U n) const { return n*8+(i%8); }
    U Player(U n) const { return gsmplayer::Bits(i,n); }
    U ListSize() const { return i%8; }
    U Entry(U n) const { return i*16+n; }
};
inline void Item(U key,U value) { std::printf(" %u.%08x",key,value); }
inline void Empty() { std::printf(" -"); }
inline void Player(U id,U length) { std::printf(" p%08x.%u",id,length); }
template<class Test> int Run(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):256;
    std::setvbuf(stdout,nullptr,_IONBF,0);
    for (U i=0;i<n;++i) {
        Trial t{i};
        std::printf("%u",i);
        Test v(t);
        v.List(t);
        v.Dump();
        U size=t.Size();
        for (U j=0;j<3;++j) {
            v.Lookup(Byte(gsmplayer::Bits(i,j)));
            if (size) {
                U first=gsmplayer::Bits(i,5+j)%size;
                v.LookupIndex(first);
                U last=first+1;
                if (j) last=first+gsmplayer::Bits(i,8+j)%(size-first+1);
                v.Erase(first,last,!j);
                size-=last-first;
            }
            v.Dump();
        }
        if (i%3) v.Erase(0,size,false);
        v.Dump();
        std::putchar('\n');
    }
    return 0;
}
} // namespace scgamecontainers
