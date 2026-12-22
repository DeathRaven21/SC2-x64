#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace uipause {
using U=std::uint32_t;
constexpr char name[]="TogglePauseNoUI";
inline void Check(bool ok) { if (!ok) std::abort(); }
inline void Packet(const char* bytes,U size) {
    std::printf(" /");
    for (U i=0;i<size;++i) std::printf("%02x",unsigned(static_cast<unsigned char>(bytes[i])));
}
inline void Notify(U id,bool flag) { std::printf(" E%u%d",id,int(flag)); }
inline void State(int depth,bool current,bool pending,bool requested,bool local,U beat,
                  bool effective,std::int64_t release,std::int64_t timestamp,U signals) {
    std::printf(" %d:%d%d%d%d:%u:%d:%lld:%lld:%u",depth,int(current),int(pending),
                int(requested),int(local),beat,int(effective),static_cast<long long>(release),
                static_cast<long long>(timestamp),signals);
}
struct Plan {
    U i;
    bool Session() const { return i%29!=0; }
    bool Blocked() const { return (i&1)!=0; }
    bool Local() const { return (i&2)!=0; }
    bool Current() const { return (i&4)!=0; }
    bool Pending() const { return (i&8)!=0; }
    bool Requested() const { return (i&16)!=0; }
    bool Held() const { return (i&32)!=0; }
    bool Events() const { return i%7!=1; }
    U Beat() const { return i%3==0?~0u:i%3==1?0u:i*178979u; }
    U Initial() const { return (i/17)%2?Beat()+7:Beat(); }
    U Depth() const { return (i/64)%5; }
};
template<class Host> int Run(int count) {
    for (U i=0;i<U(count);++i) {
        std::printf("%u",i);
        Plan p{i};
        Host h(p);
        h.Trace();
        h.Toggle();
        h.Trace();
        h.Request(true);
        h.Request(true);
        h.Trace();
        h.Request(false);
        h.Trace();
        h.Pause();
        h.Trace();
        for (U n=0;n<6;++n) h.Resume();
        h.Trace();
        h.Toggle();
        h.Trace();
        h.Frame(p.Beat()-1,3);
        h.Trace();
        h.Frame(p.Beat(),-1);
        h.Trace();
        h.Toggle();
        h.Pause();
        h.Trace();
        h.Frame(p.Beat()+1,-2);
        h.Trace();
        h.Resume();
        h.Resume();
        h.Trace();
        std::puts("");
    }
    return 0;
}
} // namespace uipause
