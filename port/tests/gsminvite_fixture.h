#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdint>
#include <string>

namespace gsminvite {
using U=unsigned;
using Byte=unsigned char;
using Id=std::uint64_t;
inline void Check(bool value,int line=__builtin_LINE()) {
    if (!value) { std::fprintf(stderr,"gsminvite check %d\n",line);std::abort(); }
}
struct Trial {
    U i;
    U Phase() const { constexpr U phases[]={0,1,2,4};return phases[i%4]; }
    bool Manager() const { return (i/4)%5!=0; }
    bool Ranked() const { return i/8%2; }
    bool Campaign() const { return i/16%2; }
    bool Loss() const { return i%7>2; }
    bool Request() const { return i%9<4; }
    bool Direct() const { return (i/6)%2; }
    bool Invite() const { return i%11!=2; }
    bool Replace() const { return i/7%2; }
    bool Platform() const { return (i/5)%3!=2; }
    bool Live() const { return i%13<9; }
    bool Accept() const { return (i/3)%2; }
    bool Flag() const { return (i/13)%2; }
    bool Voice() const { return (i/23)%2; }
    bool Notify() const { return i/17%2; }
    Id User() const { return (i%5)?0x76540000000122ULL+i:0; }
    Id Inviter(U j) const { return (0xadef006700000000ULL+i*1093)^(Id(j)<<32); }
    Id Session(U j) const { return 0x901ef45601800000ULL+17*i+j; }
    Byte Type(U j) const { return Byte(i*31+11*j); }
    std::string Name() const { return std::string(i%29,'p')+std::to_string(i); }
    U Seed() const { return 255+3*i; }
};
inline void Started() { std::printf(" started"); }
inline void Exit(int v) { std::printf(" exit%d",v); }
inline void Game(U seed) { std::printf(" game%u",seed); }
inline void Offer(bool flag,Byte mode,Id session,Id inviter) {
    std::printf(" offer%u.%u.%llu.%llu",flag,mode,(unsigned long long)session,(unsigned long long)inviter);
}
inline void State(U phase,U mode,bool pending,bool connected,bool queued,U done,bool attached,U manager) {
    std::printf(" =%u.%u.%u.%u.%u.%u.%u.%u",phase,mode,pending,connected,queued,done,attached,manager);
}
inline void Player(Id profile,U id,bool human,bool observer,bool flag,bool voice,const char* name) {
    std::printf(" p%llu.%u.%u.%u.%u.%u[%s]",(unsigned long long)profile,id,human,observer,flag,voice,name);
}
template<class Driver> int Run(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):512;
    for (U i=0;i<n;++i) {
        Trial t{i};
        std::printf("%u",i);
        {
            Driver d(t);
            if (t.Invite()) {
                d.Queue(t,0);
                if (t.Replace()) d.Queue(t,1);
            }
            if (t.Request()) d.Request();
            if (t.Loss()) d.Loss(t.Direct());
            d.Show();
            d.Step();
            d.Show();
            d.Step();
            d.Show();
        }
        std::putchar('\n');
    }
    return 0;
}
} // namespace gsminvite
