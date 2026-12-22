#pragma once
#include "gsmplayer_fixture.h"

namespace steampoll {
using gsmplayer::Check;
using gsmplayer::U;
inline U Bits(float v) { U out;std::memcpy(&out,&v,4);return out; }
struct Case {
    U i;
    U key(U n) const { return gsmplayer::Bits(i,n); }
    U kind() const { return i%31==30?3:(i/20)%2+1; }
    U progress() const { return i%20; }
    U state() const { return i/40%7; }
    U ladder() const { return key(7)%4; }
    U lobbyType() const { return kind()==2?3:4; }
    bool multiplayer() const { return i/280%2; }
    bool dlc() const { return key(42)&1; }
    bool manager() const { return i/80%3!=0; }
    bool readable() const { return key(21)%7!=0; }
    bool hasSession() const { return i/40%4; }
    U rounds() const { return key(8)%8; }
    U previous() const { return key(9)%8; }
    float range() const { return float(key(22)%5500)+0.375f; }
    float rating(U stat) const { return float(int(key(stat)%3200)-200)+0.75f; }
    float oldTime() const { return float(i/40%10); }
    float seconds() const { return float(i/80%5)*0.5f; }
    double total() const { return double(key(52)%50000)/100.0; }
    static void Notice(U event,bool session) { std::printf(" notify(%u.%u)",event,U(session)); }
    static void Text(const char* k,const char* v) { std::printf(" %s=%s",k,v); }
    static void Number(const char* k,int v,int op) { std::printf(" %s=%d.%d",k,v,op); }
    static void Find(U flags,U distance) { std::printf(" find(%u.%u)",flags,distance); }
    static void Result(U state,U kind,U progress,bool retain,float elapsed,U rating,U rounds,U stat) {
        std::printf(" end(%u.%u.%u.%u.%x.%u.%u.%u)",state,kind,progress,U(retain),Bits(elapsed),rating,rounds,stat);
    }
};

template<class Host> int Run(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):512;
    for (U i=0;i<n;++i) {
        anires::sequence=i;
        std::printf("%u",i);
        Host(Case{i}).Exercise();
        std::putchar('\n');
    }
    return 0;
}
} // namespace steampoll
