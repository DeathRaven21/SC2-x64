#pragma once
#include "gsminvite_fixture.h"
#include "gsmpeers_fixture.h"

namespace gsmoutgoing {
using gsminvite::Id;
using gsminvite::U;
using gsminvite::Byte;
using gsminvite::Check;
using gsminvite::Player;
using gsminvite::Offer;
using gsmpeertest::Sent;
constexpr std::int64_t now=123450001;
struct Trial : gsminvite::Trial {
    U Mode() const { return i%4; }
    bool Busy() const { return (i/4)%7==3; }
    bool LAN() const { return i%13!=4; }
    bool HasHost() const { return (i/3)%2; }
    bool Fail() const { return (i/5)%2; }
    bool Report() const { return (i/16)%2; }
    bool Profile() const { return i%5!=1; }
    bool Alt() const { return (i/2)%3; }
    float Rating(U n) const {
        constexpr float values[]={199.f,200.f,201.f,-500.f,0.f,2510.5f};
        return values[(i/7+3*n)%6];
    }
    U Host() const { return 101+i; }
    U Address() const { return 0xc0000200+(i%248); }
    unsigned short Port() const { return static_cast<unsigned short>(49152+i%15700); }
    Byte Slot() const { return Byte(i%8); }
    int Team() const { return int(i%6)-1; }
};
inline U Bits(float f) { U out;std::memcpy(&out,&f,sizeof out);return out; }
inline void Identity() { std::printf(" identity"); }
inline void Create(bool platform) { std::printf(" create%u",platform); }
inline void Connect(Id id,U port) { std::printf(" connect%llx.%u",(unsigned long long)id,port); }
inline void Leave() { std::printf(" leave"); }
inline void Notification(bool ok,U reason) { std::printf(" event%u.%u",ok,reason); }
inline void Result(bool ok,U reason,bool actor) { std::printf(" result%u.%u.%u",ok,reason,actor); }
inline void Options(Byte slot,int team,U rating,U a,U b) {
    std::printf(" [%u.%d.%08x.%08x.%08x]",slot,team,rating,a,b);
}
inline void State(U phase,U host,U pending,bool timer,bool channel,bool connected,bool close,U state) {
    std::printf(" =%u.%u.%u.%u.%u.%u.%u.%u",phase,host,pending,timer,channel,connected,close,state);
}
template<class Driver> int Run(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):512;
    for (U i=0;i<count;++i) {
        Trial t{{i}};
        std::printf("%u",i);
        {
            Driver d(t);
            bool ok=d.Join(t);
            std::printf(" ok%u",ok);
            d.Show();
            if (t.Mode()==3 && (ok || !t.Live())) d.ConnectLobby(t.Session(7));
            d.Send();
            if (t.Fail()) d.Failure();
            d.Show();
        }
        std::putchar('\n');
    }
    return 0;
}
} // namespace gsmoutgoing
