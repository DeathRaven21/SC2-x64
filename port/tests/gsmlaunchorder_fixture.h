#pragma once
#include <cstdio>
#include <cstdlib>
#include <vector>

namespace gsmlaunchorder {
using U=unsigned;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"launch order %d\n",line);std::abort(); }
}
struct Trial {
    U i;
    U Size() const {
        constexpr U sizes[]={0,1,2,3,5,8,16,31,32,33,34,39,40,41,42,43,63,64,65,96,127,255};
        return sizes[i%22];
    }
    U Id(U pos) const {
        auto x=(i*747796405u+pos*2891336453u)^0x4be32d2bu;
        x=(x^(x>>16))*2246822519u;
        switch (i/22%7) {
        case 0: return x%7;
        case 1: return x;
        case 2: return 0xffffffffu-pos;
        case 3: return pos/4;
        case 4: return i;
        case 5: return (pos&1)?0u:~0u;
        default: return (pos%5)?x:0x80000000u;
        }
    }
    U Token(U pos) const { return pos+i*263u; }
};
template<class Driver> int Run(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):512;
    for (U i=0;i<count;++i) {
        Trial t{i};
        std::printf("%u",i);
        for (U budget:{t.Size(),1u,0u}) {
            Driver d(t);
            auto result=d.Order(t,budget);
            Check(result.size()==t.Size());
            std::vector<bool> seen(t.Size());
            U previous=0;
            std::printf(" /");
            for (U token:result) {
                U pos=token-t.Token(0);
                Check(pos<t.Size() && !seen[pos] && previous<=t.Id(pos));
                seen[pos]=true;
                previous=t.Id(pos);
                std::printf("%u.",pos);
            }
        }
        std::putchar('\n');
    }
    return 0;
}
} // namespace gsmlaunchorder
