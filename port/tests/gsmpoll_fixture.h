#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <string>

namespace gsmpoll {
using U=unsigned;
using Byte=unsigned char;
constexpr std::int64_t now=1ll<<30;
inline void Check(bool value,int line=__builtin_LINE()) {
    if (!value) { std::fprintf(stderr,"gsmpoll check %d\n",line);std::abort(); }
}
inline U Bits(float f) { U out;std::memcpy(&out,&f,sizeof(out));return out; }
struct Trial {
    U i;
    U Phase() const { return 1+i%4; }
    bool Steam() const { return (Phase()==1 || Phase()==4) && i/4%2; }
    U Mode() const { return Steam()?3:2; }
    bool Active() const { return (i/9)%4!=1; }
    bool Ready() const { return i%7<3; }
    bool Report() const { return i/16%2; }
    bool Callbacks() const { return i%6>2; }
    U Count() const { return i/3%4; }
    U Pending() const { return (i/2)%4; }
    U Arrival() const { return i/7%3; }
    bool HasId(U j) const { return (j+i)%2; }
    float Age(U j) const {
        constexpr float values[]={0,10000,10000.125f,20000,9999.875f};
        return values[(i+2*j)%5];
    }
    std::uint64_t Since(U j) const {
        constexpr int age[]={0,10239,10240,10241,81920};
        return now-age[(i+3*j)%5];
    }
    float Seconds() const { return float((i/11)%5)/16.f; }
    float Duration() const { return i%3?0.125f:0.f; }
    float Rate() const { return float((i*11)%37); }
    U Notice() const { return (i&1)?345+i:~0u; }
};
inline void Send(U id,const char* data,U n) {
    std::printf(" send%u.",id);
    for (U i=0;i<n;++i) std::printf("%02x",Byte(data[i]));
}
inline void Accept(U id,std::uint64_t v,U port) {
    std::printf(" accept%u.%llu.%u",id,(unsigned long long)v,port);
}
inline void Disconnect(U id) { std::printf(" disconnect%u",id); }
inline void Report(bool ok,U reason) { std::printf(" result%u.%u",ok,reason); }
inline void Joined(bool ok,U reason) { std::printf(" join%u.%u",ok,reason); }
inline void Lost() { std::printf(" lost"); }
inline void Removed(U id) { std::printf(" remove%u",id); }
inline void Mute(U id) { std::printf(" mute%u",id); }
inline void Provider(float dt) { std::printf(" provider%08x",Bits(dt)); }
inline void Poll() { std::printf(" poll"); }
inline void RunCallbacks() { std::printf(" callbacks"); }
inline void VoiceTick() { std::printf(" voice"); }
inline void ManagerTick(float dt) { std::printf(" manager%08x",Bits(dt)); }
inline void Refresh() { std::printf(" refresh"); }
inline void Established(U id) { std::printf(" established%u",id); }
inline void Notice(U id) { std::printf(" notice%u",id); }
inline void State(U phase,U pending,U peers,U players,bool closing,float duration) {
    std::printf(" =%u.%u.%u.%u.%u.%08x",phase,pending,peers,players,closing,Bits(duration));
}
template<class Driver> int Run(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):512;
    for (U i=0;i<n;++i) {
        std::printf("%u",i);
        Trial t{i};
        {
            Driver test(t);
            test.Step(t);
        }
        std::putchar('\n');
    }
    return 0;
}
} // namespace gsmpoll
