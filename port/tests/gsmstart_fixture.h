#pragma once
#include <cstdio>
#include <cstdlib>

namespace gsmstart {
using U=unsigned;
inline void Check(bool value,int line=__builtin_LINE()) {
    if (!value) { std::fprintf(stderr,"gsmstart %d\n",line);std::abort(); }
}
struct Trial {
    U i;
    U Mode() const { return i%5; }
    U ProviderBits() const { return (i/5)%8; }
    U Connector() const { return (i/40)%4; } // absent, empty, live, expired
    bool UseConnector() const { return i%7>1; }
    unsigned short Port() const { return static_cast<unsigned short>(i*631); }
    U Flags() const { return 0x123000u+53*i; }
    bool Busy() const { return (i%11)==3; }
    bool ThroughManager() const { return i%3!=0; }
};
inline void BeginLAN(U port,U flags) { std::printf(" lan%u.%u",port,flags); }
inline void BeginSteam(U port) { std::printf(" steam%u",port); }
inline void Create(U protocol,U port) { std::printf(" connector%u.%u",protocol,port); }
inline void Launch(U state,U phase) { std::printf(" provider%u.%u",state,phase); }
inline void Display(bool ok,U state,U phase,bool current,bool alive) {
    std::printf(" %u.%u.%u.%u.%u",ok,state,phase,current,alive);
}
template<class Client> int Run(int argc,char** argv) {
    std::setvbuf(stdout,nullptr,_IONBF,0);
    U n=argc>1?U(std::atoi(argv[1])):256;
    for (U i=0;i<n;++i) {
        std::printf("%u",i);
        Client test(Trial{i});
        test.Start();
        std::putchar('\n');
    }
    return 0;
}
} // namespace gsmstart
