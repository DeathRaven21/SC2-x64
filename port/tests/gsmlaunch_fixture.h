#pragma once
#include <cstdio>
#include <cstdlib>
#include <string>

namespace gsmlaunch {
using U=unsigned;
using Byte=unsigned char;
inline void Check(bool value,int line=__builtin_LINE()) {
    if (!value) { std::fprintf(stderr,"gsmlaunch check %d\n",line);std::abort(); }
}

struct Trial {
    U i;
    U Count() const { return (i/3)%7; }
    U Id(U n) const { return (i%5==1 && n==5)?Id(1):(19+3*n+(n>=4?0x80000000u:0)); }
    U Owner() const { return Id((i/7)%7); }
    bool Active() const { return i%11!=1; }
    bool Attached() const { return i%13!=2; }
    bool Human(U n) const { return (i+7*n)%9>1; }
    bool Observer(U n) const { return (i/5+2*n)%7==1; }
    bool Ready(U n) const { return (i/7+3*n)%5!=4; }
    bool Finalized(U n) const { return (i/13+5*n)%4<2; }
    std::string Name(U n) const {
        return (n%2?"a lengthy player name ":"p")+std::to_string(9*n+i);
    }
    U Mode() const { return (i/7)%5; }
    bool Provider() const { return i%11>3; }
    bool Row(U n) const { return ((i/11+3*n)%5!=0) && n<5; }
    bool Connected(U n,U m) const { return i%2 || (i*3+n+2*m)%7!=0; }
    U Sends() const { return (i/3)%5; }
    bool Result() const { return i%2==0; }
    bool Force() const { return (i%3)==1; }
    bool Plain() const { return (i%3)==2; }
};

inline void Report(bool result,const char* reason) {
    std::printf(" %d[",result);
    if (reason) while (*reason) {
        std::putchar(*reason=='\n'?'|':*reason);
        ++reason;
    }
    std::putchar(']');
}
inline void Sent(U id,const Byte* p,U n) {
    std::printf(" s%u:",id);
    for (U j=0;j<n;++j) std::printf("%02x",p[j]);
}
template<class Client> int Run(int argc,char** argv) {
    std::setvbuf(stdout,nullptr,_IONBF,0);
    U count=argc>1?U(std::atoi(argv[1])):128;
    for (U i=0;i<count;++i) {
        std::printf("%u",i);
        Client test(Trial{i});
        test.Run();
        std::putchar('\n');
    }
    return 0;
}
} // namespace gsmlaunch
