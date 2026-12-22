#pragma once
#include "mainmenu_fixture.h"

namespace skirmishstate {
using mainmenu::Check;
using mainmenu::U;
struct Trial {
    U i;
    bool Flag(U n) const { return ((i*2654435769u)>>n)&1; }
    int Row() const { return int(i%12)-3; }
    int Offset() const { return int(i*2654435769u); }
    int Count() const { return int(i%49); }
    const char* Map() const {
        constexpr const char* values[]{"abc","","asset_with_a_long_name","mixedCase"};
        return values[(i>>4)%4];
    }
};
inline Trial trial{};
inline void Display(const char* map) { std::printf(" display[%s]",map); }
inline void Pending(bool ok,bool session,bool map,bool slots) {
    std::printf(" %d%d%d%d",ok,session,map,slots);
}
inline void Controls(bool menu,bool active,int row,bool focus,bool blocked,bool changed,bool mp) {
    std::printf(" %d%d/%d/%d%d%d%d",menu,active,row,focus,blocked,changed,mp);
}
inline void Popups(bool scene,bool player,bool excluded,bool customAI,bool selected,int offset,int count) {
    std::printf(" %d%d%d%d%d/%d/%d",scene,player,excluded,customAI,selected,offset,count);
}
inline void State(U selected,bool blocked,bool active,bool initialized) {
    std::printf(" %u/%d%d%d",selected,blocked,active,initialized);
}
template<class T> int Run(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):4096;
    for (U i=0;i<count;++i) {
        trial={i};
        std::printf("%u",i);
        T test;
        test.Start();
        test.Dump();
        test.Change();
        test.Dump();
        std::printf("\n");
    }
    return 0;
}
} // namespace skirmishstate
