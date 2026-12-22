#pragma once
#include "mainmenu_fixture.h"

namespace skirmishdraw {
using mainmenu::U;
using mainmenu::Check;
enum Id { Row=0,Left=9,Right=18,CheckBox=27,Mark=36,Key=45,Value=49,Title=53,Faction,RightText,Color,Count };
constexpr auto script=R"lua(
function LOC(name) return name end
lobby={aitypes={{key='easy',name='Green'},{key='normal',name='Amber'},{key='hard',name='Red'}}}
palette={GameColors={FactionColors={{},{},{},{},[256]={}}}}
for i=1,3 do
    for j=1,5 do palette.GameColors.FactionColors[i][j]={ui_flag='flag_'..i..'_'..j} end
end
function doscript(path,env)
    if path=='/lua/ui/lobby/aitypes.lua' then env.aitypes=lobby.aitypes end
end
)lua";
inline std::string Name(U j) {
    if (j<Key) {
        const auto row=std::to_string(1+j%9);
        if (j<Left) return "selection0"+row;
        if (j<Right) return "sel0"+row+"_arrow_l";
        if (j<CheckBox) return "sel0"+row+"_arrow_r";
        return (j<Mark?"checkbox0":"check0")+row;
    }
    if (j<Title) return (j<Value?"key0":"value0")+std::to_string(1+(j-Key)%4);
    constexpr const char* names[]{"label_title","faction02","value02_right","color03"};
    return names[j-Title];
}
inline int Parent(U j) {
    if (j<Left || j==Title) return -1;
    if (j<Key) return j%9;
    if (j<Title) return (j-Key)%4;
    return j==Color?2:1;
}
struct Trial {
    U i;
    U Mix() const { return i*2654435769u; }
    bool Human() const { return i&1; }
    bool Any() const { return i&2; }
    U WhichFaction() const { return i%37==1?255:(Mix()>>9)%3; }
    int Team() const { return int((Mix()>>15)%6)-1; }
    U Position(U row) const { return row==2 && i%5==4?1:row; }
    U Selected() const { return (i>>2)%4; }
    U State(U row) const { return (Mix()>>(row*2))%3; }
    int ColorIndex() const { return int((Mix()>>21)%8)-1; }
    const char* Player() const { return i%3?"A player":"Long controller player name"; }
    const char* Difficulty() const {
        constexpr const char* keys[]{"","easy","normal","hard","missing"};
        return keys[(i>>4)%5];
    }
};
inline Trial trial{};
inline std::string Localize(const char* table,const char* key) {
    Check(!std::strcmp(table,"skirmish_player_options"));
    return std::string("loc/")+key;
}
inline void Refresh(U id,U state) { std::printf(" set%u=%u",id,state); }
inline void Dump(U color,U visible0,U visible1) { std::printf(" |%x/%x/%x",color,visible0,visible1); }
inline void Field(const std::string& value) { std::printf(" [%s]",value.c_str()); }
template<class T> int Run(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):4096;
    for (U i=0;i<count;++i) {
        trial={i};
        std::printf("%u",i);
        T engine;
        engine.Show();
        engine.DumpState();
        std::printf("\n");
    }
    return 0;
}
} // namespace skirmishdraw
