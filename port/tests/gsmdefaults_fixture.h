#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace gsmdefaults {
using U=unsigned;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"session defaults check %d\n",line);std::abort(); }
}
struct Trial {
    U i;
    U Player() const { return i*317+31; }
    U Slot() const { return i&7; }
    bool Attached() const { return i%3!=1; }
    std::string Text() const {
        const U sizes[]={0,1,7,15,16,17,31,32,63,180,512};
        std::string s(sizes[i%11],char('a'+i%26));
        if (s.size()>4 && i%3==0) s[3]=0;
        return s;
    }
};
inline void Show(U result,U player,U slot,U state,bool active,bool attached,U size) {
    std::printf(" %u %u %u %u %u %u %u",result,player,slot,state,active,attached,size);
}
template<class Driver> int Run(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):256;
    for (U i=0;i<count;++i) {
        Driver d;
        std::printf("%u",i);
        d.Test(Trial{i});
        std::putchar('\n');
    }
    return 0;
}
} // namespace gsmdefaults
