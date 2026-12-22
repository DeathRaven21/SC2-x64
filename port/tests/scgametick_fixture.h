#pragma once
#include "scgameowner_fixture.h"
#include <array>

namespace scgametick {
using namespace scgameowner;
using Byte=unsigned char;
struct Trial {
    U i;
    bool Host() const { return i%7!=1; }
    bool Attached() const { return i%13!=2; }
    bool Lobby() const { return i%9!=3; }
    bool Fast() const { return (i/4)%3!=1; }
    bool Auto() const { return i%4==0; }
    bool Begin() const { return i%8>2; }
    bool Pending() const { return i%5!=2 && !Auto(); }
    bool Extra() const { return i%6!=1; }
    bool MissingRow() const { return i%13==6; }
    bool MissingLink() const { return i%17==11; }
    bool Ready() const { return i%5!=3; }
    bool Done() const { return i%11!=6; }
    bool Full() const { return i%7!=3; }
    bool World() const { return i%17!=5; }
    bool Inbox() const { return i%9!=7; }
    unsigned Initial() const { return i%11==0?0:4; }
    unsigned Step(unsigned n) const {
        if (n==0) return Initial();
        if (n==1) return i%2?4:5;
        if (n==2) return 4+i%5;
        return (i/2)%3==2?0:6+i%2;
    }
    float Seconds(unsigned n) const {
        constexpr float cases[]{0.f,1.f,2.f,3.45f,0.0001f,3.1f,30.95f,32.f};
        if (n==0) return 0.f;
        if (n==1) return Fast()?2.f:3.45f;
        return cases[(i/2+n*3)%8];
    }
    unsigned Count() const { return 1+Extra(); }
    unsigned Owner() const { return 19; }
    unsigned Id(unsigned n) const { return Owner()+n; }
    unsigned Source(unsigned n) const { return n*4+1; }
    unsigned Local() const { return i%3?Source(0):Source(1); }
    unsigned Target() const { return i%7==6?3:Source(1); }
    std::uint64_t Account(unsigned n) const { return 0x12500000000ULL+(i*5)+n; }
    const char* Name(unsigned n) const { return n?"An additional participant":"Host"; }
};
inline U Bits(float value) { U result;std::memcpy(&result,&value,4);return result; }
inline std::string Label(const char* table,const char* key) {
    Check(!std::strcmp(table,"pc_matchmaking_messages"));
    if (!std::strcmp(key,"challenge_waiting")) return "Waiting for %s";
    if (!std::strcmp(key,"rejected_notification")) return "Rejected";
    Check(!std::strcmp(key,"stakes_raised_notification"));
    return "Raised %u";
}
inline void Notice(const std::string& text) { std::printf(" notice[%s]",text.c_str()); }
inline void Challenge(unsigned type,const std::string& name,std::int64_t id) {
    std::printf(" request%u[%s].%llu",type,name.c_str(),static_cast<unsigned long long>(id));
}
inline void Dump(bool launching,float countdown,bool pending,float left,U rounds,U phase) {
    State(launching,countdown);
    std::printf(" %u.%08x.%u.%u",U(pending),Bits(left),rounds,phase);
}
template<class Test> int Run(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):256;
    std::setvbuf(stdout,nullptr,_IONBF,0);
    Test test;
    for (U i=0;i<n;++i) {
        visible=i%7==4;
        ticks=i;
        std::printf("%u",i);
        test.Step(Trial{i});
        std::putchar('\n');
    }
    return 0;
}
} // namespace scgametick
