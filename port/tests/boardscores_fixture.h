#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace boardscores {
using U=unsigned;
using Id=std::uint64_t;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"board score %d\n",line);std::abort(); }
}
inline U Bits(float x) { U u;std::memcpy(&u,&x,4);return u; }
inline void Message(const char* text) { std::printf(" [%s]",text); }
inline void Write(const char* name,U mode,int value) {
    std::printf(" %s=%u.%d",name,mode,value);
}
struct Trial {
    U i;
    bool Enabled() const { return i%23!=11; }
    bool Loaded() const { return i%43!=16; }
    bool Ready() const { return i%19!=8; }
    bool PlayerStats() const { return i%17!=7; }
    bool Single() const { return i%13==1; }
    bool Ranked() const { return !Single() && i%3==0; }
    bool Options() const { return i%6==1; }
    bool Won() const { return i%5<=2; }
    U Rounds() const { return i/7%4; }
    U Players() const { return i%7<5?2:i/7%6+3; }
    U Local() const { return (i/11)%Players(); }
    U PlayerId(U p) const { return 120+p; }
    int Army(U p) const { return i%21==4 && p!=Local()?-1:int(p); }
    bool Observer(U p) const { return p!=Local() && (i+3*p)%11==6; }
    bool Human(U p) const { return p==Local() || (i%8!=3 && !Observer(p)); }
    int Team(U p) const { return i%4==0?-1:int(p%2); }
    U Faction(U p) const { return (p+(i/8)%3)%3; }
    const char* Victory() const {
        switch (i/9%6) {
        case 0: case 1: return "demoralization";
        case 2: return "DemoralizationExtended";
        case 3: case 4: return "domination";
        default: return "sandbox";
        }
    }
    const char* Map() const {
        switch (i/3%7) {
        case 0: return "Test Map";
        case 1: return "wins";
        case 2: return "Wins";
        case 3: return "TEST MAP";
        default: return "none";
        }
    }
    const char* Omit() const {
        switch (i%37) {
        case 2: return "Ass_TotalSkirmishTime";
        case 3: return "Uni_Games Played Versus AI";
        case 4: return "Sup_Units Killed";
        case 5: return "AssRanked1v1_EloRating_s2";
        case 6: return "AssRanked1v1_WaitTime";
        case 7: return "AssRanked1v1_Games Played";
        case 8: return "AssRanked1v1_Wins_s2";
        case 9: return "Losses";
        case 10: return "Ass_Wins";
        default: return "";
        }
    }
    U Index() const { return i%2?101:178; }
    float Rating() const { return 1000.f+float((i*137)%19003)/8; }
    float Wait() const { return float(i*7%459)/8; }
    float Sample(U n) const {
        if (n==1 && i%17==0) return -192.25f;
        if (n==0 && i%31==0) return 3.1e10f;
        if (n==2 && i%18==0) return -229.75f;
        return float((i*91+n*3787)%230000)/16.f;
    }
    int Start(const char* name) const {
        const int totals[]{0,8,9,10,23,24,25,98,99,100,498,499,500,998,999,1000,2000};
        int games=totals[(i/5)%17];
        int wins=games*int(i%9)/8;
        if (std::strstr(name,"Wins")) return wins;
        if (std::strstr(name,"Losses")) return games-wins;
        if (std::strstr(name,"Games Played")) return games;
        U seed=i;
        for (auto p=name;*p;++p) seed=seed*31+U(*p);
        return int(seed%3000)-325;
    }
};
template<class Driver> int Run(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):128;
    for (U i=0;i<n;++i) {
        std::printf("%u",i);
        Trial t{i};
        Driver d(t);
        if (i%9==8) d.Ready();
        d.Submit(t);
        std::putchar('\n');
    }
    return 0;
}
} // namespace boardscores
