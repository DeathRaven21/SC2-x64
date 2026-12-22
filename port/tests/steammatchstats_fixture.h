#pragma once
#include <cstdio>
#include <cstring>
#include <cstdlib>

namespace steammatchstats {
using U=unsigned;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"match stats check %d\n",line);std::abort(); }
}
inline U Bits(float x) {
    U u;
    std::memcpy(&u,&x,4);
    return u;
}
inline U stores=0,writes=0;
struct Trial {
    U i;
    U Mode() const { return i%16; }
    bool Campaign() const { return Mode()==0; }
    bool Network() const { return Mode()>1; }
    bool Ranked() const { return Mode()>=10; }
    bool Disconnect() const { return Mode()>=12; }
    bool Owner() const { return i%31!=7; }
    bool Enabled() const { return i%13!=8; }
    bool Ready() const { return i%23!=3; }
    U Players() const { return Ranked()?2:2+(i/16)%7; }
    U Local() const { return (i/13)%Players(); }
    U Id(U j) const { return 11+j; }
    U Faction(U j) const { return (i/9+j)%3; }
    bool Observer(U j) const { return !Ranked() && j!=Local() && (j+i)%5==0; }
    bool Human(U j) const { return j==Local() || (Mode()!=2 && !Observer(j)); }
    int Team(U j) const {
        if (Ranked() || Mode()==3) return -1;
        switch (i/7%4) {
        case 0: return int(j%2);
        case 1: return int(j);
        case 2: return j%3?int(j%2):-1;
        default: return 2;
        }
    }
    float Rating(U j) const { return 850.f+float((i*217+j*2503)%42000)/32.f; }
    U Rounds() const { return (i/11)%5; }
    const char* Victory() const {
        switch (i/16%10) {
        case 0: case 1: case 2: return "demoralization";
        case 3: return "domination";
        case 4: return "Demoralization";
        case 5: return "DOMINATION";
        case 6: return "Demoralization_extended";
        case 7: return "Domination_extended";
        case 8: return "demoral";
        default: return "some-other-condition";
        }
    }
    bool Won(U pass) const { return ((i+pass)/3)%2==0; }
    float Sample(U n,U pass) const {
        if (n==0 && i%37==0) return 3.e12f;
        if (n==13 && i%37==1) return -3.e12f;
        return float(int((i*197+pass*1852+n*384)%90001)-19225)/8.f;
    }
    template<typename F> void Seed(F f) const {
        if (!Ready()) return;
        f(179,(i/9)%6);
        f(180,(i/5)%61);
        f(81,7);
        f(82,4);
        f(83,3);
        f(41,213);
    }
};
inline void Entry(U k,U integer,U value,U count,U seconds) {
    if (integer || value || count || seconds)
        std::printf(" %u.%x.%x.%x.%x",k,integer,value,count,seconds);
}
inline void Report(bool changed,U a,U b,U c,U d,bool win,bool disconnected) {
    std::printf(" R%u.%x.%x.%x.%x.%u.%u",changed,a,b,c,d,win,disconnected);
}
template<typename Driver>
int Run(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):128;
    for (U i=0;i<count;++i) {
        Trial t{i};
        stores=writes=0;
        Driver d(t);
        std::printf("%u",i);
        d.ReportRating(2);
        for (U pass=0;pass<=i%3;++pass) {
            d.Sync(t,pass);
            const U expected=t.Owner() && t.Ready() && t.Enabled()?pass+1:0;
            Check(stores==expected && writes==181*expected);
            std::printf(" W%u.%u",stores,writes);
            d.ReportRating(pass);
            d.ReportRating(2);
            d.Dump();
        }
        std::putchar('\n');
    }
    return 0;
}
} // namespace steammatchstats
