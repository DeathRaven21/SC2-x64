#pragma once
#include "steammatch_fixture.h"

namespace steamranked {
using namespace steamowner;
struct Case : Trial {
    bool ranked() const { return index%4!=3; }
    U mode() const { return index%3?0:index%5; }
    U faction() const { return U(Key(6))%6; }
    bool challenge() const { return index%5==0; }
    bool enabled() const { return index%11!=1; }
    bool haveStats() const { return index%13!=2; }
    bool ready() const { return index%17!=6; }
    U started() const { return index%6?1:0; }
    U finished() const { return index%7==4; }
    U rounds() const { return index%9; }
    U prior() const { return index%5?101:178; }
    float score(U column) const { return float(int(Key(column)%24000)-2500)*0.125f; }
    static void Exit(int reason,bool now) { std::printf(" exit(%d.%u)",reason,U(now)); }
    static void Recover(U rating,Id user) { std::printf(" recover(%u.%llx)",rating,Wide(user)); }
    static void Request() { std::printf(" request"); }
    static bool Store() { std::printf(" store");return true; }
    static void Match(bool ranked,U event,U low,U high,const char* me,U rating) {
        std::printf(" match(%u.%u.%u.%u.%s.%u)",U(ranked),event,low,high,me,rating);
    }
    static void State(U success,U state,U kind,U progress,U action,int mode,U faction,U flag,
                      U rating,float range,U players,U pending,U type,U ranked,float low,float high) {
        std::printf(" state(%u.%u.%u.%u.%u.%d.%u.%u.%u.%g.%u.%u.%u.%u.%g.%g)",
                    success,state,kind,progress,action,mode,faction,flag,rating,double(range),
                    players,pending,type,ranked,double(low),double(high));
    }
    static void Profile(U started,U finished,float a,float b) {
        U x=0,y=0;
        std::memcpy(&x,&a,4);
        std::memcpy(&y,&b,4);
        std::printf(" profile(%u.%u.%x.%x)",started,finished,x,y);
    }
};
template<class Host> int Run(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):512;
    for (U i=0;i<n;++i) {
        anires::sequence=i;
        Case c{{i}};
        std::printf("%u",i);
        {
            Host host(c);
            host.Exercise();
        }
        std::putchar('\n');
    }
    return 0;
}
} // namespace steamranked
