#pragma once
#include "skirmishedit_fixture.h"

namespace skirmishchoices {
using mainmenu::U;
using mainmenu::Check;
using skirmishedit::script;
enum Action { AI,Team,Color,Faction };
constexpr const char* names[]{"g_name_dropdown","g_team_dropdown","g_color_dropdown",
                              "g_faction_dropdown","lb_name_dropdown"};
struct Trial {
    U i;
    U Mix() const { return i*2654435769u; }
    bool Has(U control) const { return (Mix()>>(control*3+1))%7!=1; }
    bool Observer(U seat) const { return (Mix()>>(seat+10))&1; }
    bool Any(U seat) const { return (Mix()>>(seat+19))&1; }
    bool Human(U seat) const { return !seat || (Mix()>>(seat+24))&1; }
    U Race(U seat) const { return ((Mix()>>15)+seat)%3; }
    U Seat() const { return (i>>2)%4; }
    Action Choice() const { return Action(i%4); }
    int Key() const { return i%9?1:2; }
    int Selected() const { return i%7?1+int((i>>5)%2):-1; }
    const char* Argument() const {
        constexpr const char* args[]{"1"," 2","3x","  +4  long argument","-1","0","6","?"};
        return args[(i>>4)%(Choice()==Faction?4:8)];
    }
};
inline Trial trial{};
inline U draws;
inline U Random(U size) {
    Check(size==3);
    U value=((trial.Mix()>>18)+draws++)%size;
    std::printf(" r%u",value);
    return value;
}
inline void Player(U id,int team,int color,int secondary,U faction,bool any,
                   const char* name,const char* difficulty) {
    std::printf(" [%u %d %d %d %u %d %s %s]",id,team,color,secondary,faction,int(any),name,difficulty);
}
inline void Show(U id) { std::printf(" select%u",id); }
inline void State(bool result,U visible) { std::printf(" |%d/%x",int(result),visible); }
template<class T> int Run(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):4096;
    for (U i=0;i<count;++i) {
        trial={i};
        draws=0;
        std::printf("%u",i);
        T engine;
        engine.Choose();
        std::printf("\n");
    }
    return 0;
}
} // namespace skirmishchoices
