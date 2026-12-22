#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace gsmplayerscore {
using U=unsigned;
using Id=std::uint64_t;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"score check %d\n",line);std::abort(); }
}
inline U Bits(float f) { U u;std::memcpy(&u,&f,4);return u; }
constexpr const char* labels[]={
    "TotalScore",
    "Time_Played",
    "Units_History",
    "Units_Experimentals_Built",
    "Units_Killed",
    "Enemies_Killed",
    "Enemies_Experimentals_Destroyed",
    "Enemies_Commanders_Destroyed",
    "Units_TotalDamageDealt",
    "Units_TotalDamageReceive",
    "Economy_TotalProduced_Mass",
    "Economy_TotalConsumed_Mass",
    "Economy_Reclaimed_Mass",
    "Economy_TotalProduced_Energy",
    "Economy_TotalConsumed_Energy",
    "Economy_TotalProduced_Research",
    "Economy_Income_Research",
    "Economy_Research_Units_Unlocked",
    "Economy_Research_Learned_Count",
    "Experience_Earned",
    "unrelated"
};
struct Trial {
    U i;
    U Count() const { return i%19+1; }
    U First() const { return i/3%Count(); }
    U End() const { return First()+i/7%(Count()-First()+1); }
    Id User(U n) const { return (0xcdef760102430000ULL+i*529)^(Id(n)<<37); }
    U Player(U n) const { return (i%5==0?0xfffffff4u:i*101u)+n; }
    int Team(U n) const { return int((i+n)%5)-1; }
    bool Defeated(U n) const { return (i+n)%3==0; }
    bool Present(U n,U k) const {
        if ((i+n)%7==0) return false;
        return (i+n)%5==0 || (i+3*n+k)%4;
    }
    float Value(U n,U k) const {
        if (!k) return float(int((i+7*n)%9)-4)*5.25f;
        if (!((i+n+k)%11)) return -0.f;
        return float(int((i*39+n*13+k*7)%1000)-500)*.125f;
    }
};
inline void Fields(Id user,U player,bool survived,int team,U weight,const U* stats,U count) {
    std::printf(" %llx.%u.%u.%d.%08x.%u:",(unsigned long long)user,player,survived,team,weight,count);
    for (U j=0;j<20;++j) std::printf("%08x",stats[j]);
}
template<class Driver> int Run(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):256;
    for (U i=0;i<count;++i) {
        std::printf("%u",i);
        Trial t{i};
        Driver d;
        for (U n=0;n<t.Count();++n) d.Add(t,n);
        d.Show();
        d.Erase(t.First(),t.End());
        d.Show();
        std::putchar('\n');
    }
    return 0;
}
} // namespace gsmplayerscore
