#pragma once
#include "mainmenu_fixture.h"

namespace skirmishedit {
using mainmenu::U;
using mainmenu::Check;
constexpr auto script=R"lua(
function LOC(key) return key end
function import(path)
    assert(path=='/lua/ui/lobby/aiNames.lua')
    return {ainames={uef={'Blue','Rose','Peak'},cybran={'Zero','Beta','Nova'},
                     illuminate={'Violet','Emerald','Jade'}}}
end
lobby={aitypes={{key='easy',name='Easy AI'},{key='hard',name='Hard AI'},
                {key='expert',name='Expert AI'}}}
palette={GameColors={FactionColors={{1,2,3,4,5},{1,2,3,4,5},{1,2,3,4,5}}}}
empty={GameColors={FactionColors={{},{},{}}}}
function doscript(path,env)
    if path=='/lua/ui/lobby/aitypes.lua' then env.aitypes=lobby.aitypes end
end
)lua";
struct Trial {
    U i;
    U Mix() const { return i*2654435769u; }
    bool Reverse() const { return i&1; }
    bool Human() const { return i&2; }
    bool Any() const { return i&4; }
    bool HasColor() const { return i%13!=4; }
    U Faction() const { return (Mix()>>17)%3; }
    int Team() const { return int((i>>3)%7)-1; }
    U Color() const { return (Mix()>>14)%5; }
    const char* Palette() const { return i%17==1?"empty":"palette"; }
    U Count() const { return i%17==1?1:1+(Mix()>>20)%4; }
    U Used(U j) const { return (Color()+1+j)%5; }
    const char* Difficulty() const {
        constexpr const char* values[]{"","easy","hard","expert","other"};
        return values[(i>>5)%5];
    }
};
inline Trial trial{};
inline U draws;
inline U Random(U count) {
    Check(count==3);
    auto value=(trial.Mix()>>9)+draws++;
    std::printf(" r%u",value%count);
    return value%count;
}
inline void State(int team,U faction,bool any,const char* name,int a,int b,const char* diff) {
    std::printf(" |%d/%u/%d/%s/%d/%d/%s",team,faction,int(any),name,a,b,diff);
}
template<class T> int Run(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):4096;
    for (U i=0;i<count;++i) {
        trial={i};
        draws=0;
        std::printf("%u",i);
        T engine;
        for (int row:{0,1,2,3,4,-1}) engine.Cycle(row,trial.Reverse());
        for (int row:{1,3,0,2}) engine.Cycle(row,!trial.Reverse());
        std::printf("\n");
    }
    return 0;
}
} // namespace skirmishedit
