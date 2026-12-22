#pragma once
#include "mainmenu_fixture.h"

namespace skirmishflags {
using mainmenu::U;
using mainmenu::Check;
constexpr auto script=R"lua(
palette={GameColors={FactionColors={{},{},{}}}}
palette.GameColors.FactionColors[0]={}
for f=1,3 do
    for j=1,f*3 do
        local path='/textures/flags/'..f..'/'..j..'.dds'
        palette.GameColors.FactionColors[f][j]={ui_flag=j%3==0 and '' or path}
    end
end
)lua";
struct Trial {
    U i;
    int Faction() const { return int(i%6)-1; }
    int Index() const { return int((i/6)%14)-2; }
    bool Read() const { return i%13!=5; }
};
inline Trial trial{};
inline bool Reader(const char* path) {
    Check(!std::strcmp(path,"/lua/common/GameColors.lua"));
    std::printf(" read");
    return trial.Read();
}
template<class T> int Run(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):2048;
    T engine;
    for (U i=0;i<count;++i) {
        trial={i};
        std::printf("%u",i);
        auto faction=engine.Faction(trial.Faction());
        auto flag=engine.Flag(trial.Faction(),trial.Index());
        std::printf(" [%s/%s]\n",faction.c_str(),flag.c_str());
    }
    return 0;
}
} // namespace skirmishflags
