#pragma once
#include <cstdio>
#include <cstdlib>
#include <string>

namespace gsmrequests {
using U=unsigned;
using Byte=unsigned char;

inline void Check(bool good,int line=__builtin_LINE()) {
    if (!good) { std::fprintf(stderr,"gsmrequests %d\n",line);std::abort(); }
}
struct Trial {
    U i;
    bool Guest() const { return i%2==1; }
    U Mask() const { return i%5==1?0u:0x12u; }
    U Id(U n) const { return 113+i+7*n; }
    U Local() const { return (i/3)%3; }
    U Host() const { return i%7==2?999:33+(i/2)%3; }
    U Count() const { return (i/7)%4; }
    Byte Slot(U n) const { return Byte(n==2 && i%3==1?1:n); }
    Byte Target() const { return Byte(i*37); }
    Byte RejectTarget() const { return Byte(Mask()?1:32*(i%8)); }
    U Channel() const { return (i/9)%4; }
    const char* Text() const {
        const char* data[]={"","all set","waiting at the far side of the bridge","one\ttwo","ready!"};
        return data[(i/2)%5];
    }
    U Listeners() const { return i%4; }
};
inline void Sent(U id,const Byte* p,U size) {
    std::printf(" sent%u:%u:",id,size);
    for (U n=0;n<size;++n) std::printf("%02x",p[n]);
}
inline void Chat(U id,U channel,const char* text) {
    std::printf(" chat%u.%u=%s",id,channel,text?text:"");
}
inline void Removed(U id,U reason,U human) { std::printf(" removed%u.%u.%u",id,reason,human); }
inline void ShowSlot(U key,U id,U slot) { std::printf(" p%u.%u.%u",key,id,slot); }
template<class Client> int Run(int argc,char** argv) {
    std::setvbuf(stdout,nullptr,_IONBF,0);
    U count=argc>1?U(std::atoi(argv[1])):128;
    for (U i=0;i<count;++i) {
        Trial t{i};
        std::printf("%u",i);
        Client c(t);
        c.ChatLine(t);
        for (U j=0;j<7;++j) {
            U reason=1000+i;
            bool ok=c.Step(t,j,reason);
            std::printf(" %u:%u",ok,reason);
        }
        U reason=t.i%7?0x20:1;
        for (U which:{t.Local(),(t.Local()+1)%3,(t.Local()+1)%3,8u}) {
            bool ok=c.Remove(t,which,reason);
            std::printf(" removedResult%u.%u",ok,reason);
        }
        c.Show();
        std::putchar('\n');
    }
    return 0;
}
} // namespace gsmrequests
