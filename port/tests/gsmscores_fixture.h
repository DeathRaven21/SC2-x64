#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace gsmscores {
using U=unsigned;
using Id=std::uint64_t;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"match stats check %d\n",line);std::abort(); }
}
inline U Bits(float f) { U u;std::memcpy(&u,&f,4);return u; }
constexpr const char* labels[]={"TotalScore","Time_Played","Experience_Earned","extra"};
constexpr auto script=R"(
calls=""
function import(name)
    assert(name=="/lua/user/stats/statsLogic.lua")
    return {commitStats=function(t)
        local n=0
        for k,v in pairs(t) do n=n+1 end
        calls=calls.."["..n.."/"..(t.TotalScore or -1).."/"..(t.extra or -1).."]"
    end}
end
)";
struct Trial {
    U i;
    bool Attached() const { return i%11!=3; }
    bool World() const { return i%13!=2; }
    bool Campaign() const { return i%3==1; }
    bool Board() const { return i%7!=2; }
    U Local() const { return (i/3)%3; }
    U Focus() const { return i%17==0?~0u:(i/5)%3; }
    U Slot(U n) const { return (5*n+i)%8; }
    Id User(U n) const { return 0xbcde0000aa100000ULL+Id(n)*0x120000006ULL+i; }
    int Team(U n) const { return int((i+n)%4)-1; }
    bool Human(U n) const { return (i+n*2)%5!=1; }
    bool Observer(U n) const { return (i+n*4)%7==1; }
    bool Army(U n) const { return (i+n*3)%13!=7; }
    bool Defeated(U n) const { return (i/3+n)%2==0; }
    bool Present(U n,bool final) const { return (i+n*7+U(final)*5)%11!=0; }
    bool Has(U n,U k,bool final) const { return (i+n*3+U(final)+k)%5!=0; }
    float Value(U n,U k,bool final) const { return float((i+23*n+7*k)%100+(final?100:0)); }
};
inline void Output(char event,U player,bool survived,int team,U score,U time,U experience) {
    std::printf(" %c%u.%u.%d.%x.%x.%x",event,player,survived,team,score,time,experience);
}
inline void Show(U state,bool closed,bool participant,const char* calls) {
    std::printf(" %u%u%u%s",state,closed,participant,calls);
}
template<class Driver> int Run(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):256;
    for (U i=0;i<count;++i) {
        std::printf("%u",i);
        Trial t{i};
        Driver d(t);
        if (i%4==0) d.Sync(true);
        if (i%6==0) d.Sync(false);
        if (i%8==5 && t.Attached()) d.Submit();
        if (i%10==9) d.End();
        d.Snapshot();
        d.Notify();
        d.Frame(i%3!=0,i%3!=1);
        d.Snapshot();
        d.Notify();
        d.Frame(true,true);
        d.End();
        d.Notify();
        std::printf(" %d",d.Close());
        std::printf("%d",d.Close());
        d.Sync(false);
        d.Sync(true);
        d.Snapshot();
        std::putchar('\n');
    }
    return 0;
}
} // namespace gsmscores
