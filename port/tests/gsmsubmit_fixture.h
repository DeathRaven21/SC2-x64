#pragma once
#include <cstdio>
#include <cstdlib>

namespace gsmsubmit {
using U=unsigned;
using Byte=unsigned char;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"gsmsubmit check %d\n",line);std::abort(); }
}
struct Player {
    U id;
    int team;
    Byte slot;
    bool human;
    void Display() const { std::printf(" %u.%d.%u.%u",id,team,slot,human); }
};
struct Trial {
    U i;
    bool Guest() const { return (i/16)%3==1; }
    U Local() const { return i*10+1; }
    U Source() const {
        switch ((i/4)%4) {
            case 0: return Local();
            case 1: return Local()+1;
            case 2: return Proposed().id;
            default: return ~0u;
        }
    }
    U Size(bool incoming) const { return incoming ? (i/21)%8:3; }
    Player Entry(bool incoming,U j) const {
        return {Local()+j+U(incoming && i%3==1),int(i%9+j),
                Byte(incoming ? Size(true)-1-j:j),j!=2};
    }
    Player Proposed() const {
        return {Local()+((i/5)%4),int(i)-6,Byte(i%7),bool((i/6)%2)};
    }
    U Option(bool incoming) const { return i*3+U(incoming); }
};
template<class Fixture> int Run(int argc,char** argv) {
    std::setvbuf(stdout,nullptr,_IONBF,0);
    U n=argc>1?U(std::atoi(argv[1])):128;
    for (U i=0;i<n;++i) {
        Trial t{i};
        std::printf("%u",i);
        Fixture f(t);
        bool result=f.Submit(t);
        std::printf(" =%u",result);
        f.Show();
        std::putchar('\n');
    }
    return 0;
}
} // namespace gsmsubmit
