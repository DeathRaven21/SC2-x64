#pragma once
#include "mainmenu_fixture.h"

namespace skirmishsettings {
using mainmenu::U;
using mainmenu::Check;
constexpr auto script=R"lua(
function LOC(key) return '['..key..']' end
function import(path)
    if path=='/lua/ui/lobby/lobbyOptions.lua' then return {globalOpts=opts} end
    assert(path=='/lua/ui/lobby/aiNames.lua')
    return {ainames={uef={},cybran={},illuminate={}}}
end
function build(i)
    opts={}
    local function add(key,idx,choices)
        local item={key=key,label='Title '..key,help='',pref='',ui_index=idx,
                    default=1+math.floor(i/(idx+1))%#choices,values={}}
        if key=='UnitCap' then item.x360_override='750' end
        for j,v in ipairs(choices) do
            item.values[j]={key=v,text=key..' '..v,help='Help '..v}
        end
        opts[#opts+1]=item
    end
    add('Victory',1,{'demoralization','eradication','sandbox'})
    add('UnitCap',2,{'500','1000','  245x'})
    add('TeamSpawn',3,{'fixed','random'})
    add('NoRushOption',4,{'Off','5','10'})
    add('FogOfWar',5,{'On','Off','Explored'})
    add('GameSpeed',6,{'normal','adjustable','fast'})
    add('CheatsEnabled',7,{'true','false','TRUE'})
    add('Observers',8,{'Allowed','Disallowed','allowed'})
    add('PrebuiltUnits',9,{'On','Off'})
    add('Unused',10,{'abc','def'})
end
)lua";
struct Trial {
    U i;
    U Mix() const { return i*2654435769u; }
    bool Host() const { return i&1; }
    bool Controller() const { return i&2; }
    bool DLC() const { return i&4; }
    bool Multi() const { return i%5!=2; }
    bool Initial() const { return (Mix()>>21)&1; }
    bool Label() const { return i%11!=3; }
    bool Existing() const { return (Mix()>>17)&1; }
    bool Ready(U seat) const { return (Mix()>>(seat+10))&1; }
    U Active() const { return i%3==0?U(-1):1u<<((Mix()>>12)%10); }
    int Speed() const { return (Mix()>>18)%3==0?4:1; }
    bool Adjustable() const { return (Mix()>>20)&1; }
};
inline Trial trial{};
inline std::string Localize(const char* table,const char* key) {
    Check(!std::strcmp(table,"skirmish_menu") && !std::strcmp(key,"host_changed_settings"));
    return "Host changed";
}
inline void Message(bool send,const char* line) {
    Check(send && line);
    std::printf(" send[%s]",line);
}
inline void Chat(std::string line) {
    for (char& c:line) if (c=='\n') c='/';
    std::printf(" scroll[%s]",line.c_str());
}
inline void Game(U id,U ready,const char* victory,int cap,const char* spawn,const char* delay,
                 const char* fog,int speed,bool adjustable,bool cheats,bool observers,
                 const char* prebuilt,bool dlc) {
    std::printf(" game[%u %x %s %d %s %s %s %d %d %d %d %s %d]",id,ready,victory,cap,spawn,delay,
                fog,speed,int(adjustable),int(cheats),int(observers),prebuilt,int(dlc));
}
template<class T> int Run(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):4096;
    for (U i=0;i<count;++i) {
        trial={i};
        std::printf("%u",i);
        T engine;
        engine.Apply();
        std::printf("\n");
    }
    return 0;
}
} // namespace skirmishsettings
