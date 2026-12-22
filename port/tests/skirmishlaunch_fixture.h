#pragma once
#include "mainmenu_fixture.h"

namespace skirmishlaunch {
using mainmenu::U;
using mainmenu::Check;
struct Trial {
    U i;
    U Mix() const { return i*2654435769u; }
    bool Current() const { return i%29!=3; }
    bool Host() const { return i%19!=5; }
    bool Controller() const { return i&1; }
    bool Allowed() const { return i&2; }
    U Count() const { return (i/4)%6; }
    U Capacity() const { return i%5?6:1; }
    bool DLC() const { return i&32; }
    bool PlayerDLC(U j) const { return DLC()!=(i%7==1 && j==1); }
    bool Ready(U j) const { return j!=1 || (i&128); }
    bool Observer(U j) const { return i%3==1 && j==2; }
    bool Human(U j) const { return ((Mix()>>(5+j))&1) || !j; }
    U Index(U j) const { return 27+(j==1 && i%23==1?0:j); }
    int Team(U j) const { return i%7==3?-1:i&256?int(j):1; }
    U Position(U j) const { return i%5==3?1:j; }
    int Color(U j) const { return i%11==2?2:int(j); }
    const char* Victory() const {
        constexpr const char* values[]{"demoralization","sandbox","SANDBOX_game","supremacy"};
        return values[(Mix()>>16)&3];
    }
    const char* Spawn() const {
        constexpr const char* values[]{"fixed","random","Randomize","fixed"};
        return values[(Mix()>>19)&3];
    }
    bool Repeat() const { return i%13==1; }
};
inline Trial trial{};
inline std::string Loc(const char* table,const char* key) {
    std::printf(" {%s,%s}",table?table:"-",key);
    return std::string("loc/")+key;
}
inline void Dialog(const char* msg,const char* ok,bool pause) {
    std::printf(" [%s|%s|%d]",msg,ok,int(pause));
}
inline void Submit(U type,U index,U players) { std::printf(" submit%u/%u/%u",type,index,players); }
inline void Queued() { std::printf(" queue"); }
inline bool Launch(bool force) { std::printf(" launch%d",int(force));return trial.Allowed(); }
template<class T> int Run(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):4096;
    for (U i=0;i<count;++i) {
        trial={i};
        std::printf("%u",i);
        T engine;
        for (int j=0;j<(trial.Repeat()?2:1);++j) {
            auto result=engine.Request();
            std::printf(" |%d/%d",int(result),int(engine.Pending()));
        }
        std::printf("\n");
    }
    return 0;
}
} // namespace skirmishlaunch
