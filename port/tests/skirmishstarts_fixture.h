#pragma once
#include "mainmenu_fixture.h"

namespace skirmishstarts {
using mainmenu::U;
using mainmenu::Check;
constexpr U rows=4,images=8;
struct Trial {
    U i;
    U Mix() const { return 0x9e3779b9u*i; }
    bool Valid() const { return i%13!=3; }
    bool Active() const { return i%11!=5; }
    bool Controller() const { return i%7==2; }
    bool Observer(U j) const { return (Mix()>>(16+j))&1; }
    bool Human(U j) const { return !j || ((Mix()>>(7+j))&1); }
    bool Empty() const { return i&2; }
    U SlotCount() const { return 4+(i/4)%5; }
    U Capacity() const { return (Mix()>>13)%9; }
    U Pos(U j) const { return i%5==3?2:(Mix()>>(6+j*3))%SlotCount(); }
    U Selected() const { return i%2?19+Target():19+(Mix()>>22)%5; }
    U Target() const { return 1+(i>>5)%3; }
    U Faction() const { return (Mix()>>23)%3; }
    bool Ring(U j) const { return (Mix()>>(22+j))&1; }
    const char* Spawn() const {
        constexpr const char* spawn[]{"fixed","Randomize","fixed","RANDOM"};
        return spawn[(i>>7)%4];
    }
    const char* Name() const { return i%3?"Bob":"Reserved AI player"; }
};
inline Trial trial{};
inline std::string Label(U j) { return "p"+std::to_string(j+1)+"_name"; }
inline std::string Image(U j) { return "topdown"+std::to_string(j+1)+"_img"; }
inline char Texture(const std::string& path) {
    if (path.empty()) return '-';
    if (path=="/textures/ui/common/pc/frontend/blank.dds") return 'x';
    Check(path=="/textures/ui/common/pc/frontend/skirmish/hover_startring.dds");
    return 'o';
}
inline void Submit(U id,bool human,const char* difficulty) {
    std::printf(" submit/%u/%d/%s",id,int(human),difficulty);
}
inline void Dump(U id,U groups,U count) { std::printf(" |%u/%u/%u",id,groups,count); }
template<class T> int Run(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):4096;
    for (U i=0;i<count;++i) {
        trial={i};
        std::printf("%u",i);
        T engine;
        engine.Starts(trial.Selected());
        engine.DumpState();
        if (trial.Valid()) {
            engine.Apply();
            engine.DumpState();
        }
        std::printf("\n");
    }
    return 0;
}
} // namespace skirmishstarts
