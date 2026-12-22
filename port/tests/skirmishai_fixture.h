#pragma once
#include "skirmishedit_fixture.h"

namespace skirmishai {
using mainmenu::U;
using mainmenu::Check;
using skirmishedit::script;
struct Trial {
    U i;
    U Mix() const { return i*2654435769u; }
    bool Controller() const { return i&1; }
    bool Host() const { return i&2; }
    bool Open() const { return i&4; }
    bool CustomVisible() const { return i&8; }
    bool Human(U j) const { return !j || (Mix()>>(14+j))&1; }
    bool Observer(U j) const { return (Mix()>>(17+j))&1; }
    U Capacity() const { return (Mix()>>7)%6; }
    U Id(U j) const { return j?99+j:19; }
    U Count() const { return 1+(Mix()>>24)%3; }
    U Index() const { return (i>>4)%4; }
    U Selected() const { return i%3?Id(Index()):19; }
    int Choice() const { return int((i>>6)%6)-1; }
};
inline Trial trial{};
inline U draws;
inline U Random(U count) {
    Check(count==3);
    U result=((trial.Mix()>>3)+draws++)%count;
    std::printf(" r%u",result);
    return result;
}
inline void ShowStarts(U player) { std::printf(" select%u",player); }
inline void Custom(int slot) { std::printf(" custom%d",slot); }
inline void Cue(const char* path) {
    Check(!std::strcmp(path,"SC2/SC2/Interface/XBOX360/Research/snd_UI_360_Research_Buy_Experimental"));
    std::printf(" cue");
}
inline void Player(U id,int team,U slot,U faction,U position,int color,bool any,bool human,
                   const char* name,const char* difficulty) {
    std::printf(" [%u %d %u %u %u %d %d %d %s %s]",id,team,slot,faction,position,color,
                int(any),int(human),name,difficulty);
}
inline void Popup(int mode,bool added) { std::printf(" popup%d/%d",mode,int(added)); }
inline void State(U selected,U mask,U humans,U count) {
    std::printf(" |%u/%x/%u/%u",selected,mask,humans,count);
}
template<class T> int Run(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):4096;
    for (U i=0;i<count;++i) {
        trial={i};
        draws=0;
        std::printf("%u",i);
        T engine;
        if (trial.Open()) engine.Open(trial.Index());
        else engine.Change(trial.Index(),trial.Choice());
        engine.Dump();
        std::printf("\n");
    }
    return 0;
}
} // namespace skirmishai
