#pragma once
#include "mainmenu_fixture.h"

namespace skirmishroster {
using mainmenu::U;
using mainmenu::Check;
constexpr auto script=R"lua(
function LOC(key) return key end
function import(path)
    assert(path=='/lua/ui/frontendsettings.lua')
    return {frontend_settings={ui={skirmish_pos='ring',skirmish_pos_focus='highlight'}}}
end
lobby={aitypes={{key='easy',name='Easy AI'},{key='hard',name='Hard AI'},
                {key='Custom',name='Custom AI'}}}
palette={GameColors={FactionColors={{},{},{}}}}
for i=1,3 do
    for j=1,5 do palette.GameColors.FactionColors[i][j]={ui_flag='flag_'..i..'_'..j} end
end
function doscript(path,env)
    if path=='/lua/ui/lobby/aitypes.lua' then env.aitypes=lobby.aitypes end
end
)lua";
enum Id { Name,Faction,Position,Seat,Ring,Team,Color,Mic,Muted,Stride,Count=4*Stride };
inline std::string NameOf(U id) {
    constexpr const char* fields[]{"name","faction","pos","posbg","posbg","team","color","mic","micmuted"};
    return std::string(id%Stride==Ring?"topdown":"p")+std::to_string(id/Stride+1)+"_"+fields[id%Stride];
}
struct Trial {
    U i;
    U Mix() const { return i*2654435769u; }
    bool Host() const { return i&1; }
    bool Multiplayer() const { return i&2; }
    bool Occupied(U seat) const { return ((i>>(seat+2))&1)!=0; }
    bool Visible(U id) const { return (Mix()>>(id%29))&1; }
    bool Human(U seat) const { return !seat || ((Mix()>>(13+seat))&1); }
    U Race(U seat) const { return (Mix()>>(8+seat))%9==2?255:((Mix()>>14)+seat)%3; }
    bool Observer(U seat) const { return Race(seat)==255; }
    bool Any(U seat) const { return (Mix()>>(12+seat))%5==0; }
    U Start(U seat) const { return ((Mix()>>21)+seat)%4; }
    int TeamId(U seat) const { return int(((Mix()>>12)+seat)%6)-1; }
    int Flag(U seat) const { return int(((Mix()>>17)+seat)%7); }
    U Row() const { return (Mix()>>11)%8; }
    std::string Player(U seat) const { return "Name of player "+std::to_string(seat); }
    const char* Difficulty(U seat) const {
        constexpr const char* names[]{"easy","hard","Custom","unknown"};
        return names[((Mix()>>24)+seat)%4];
    }
    template<class F> void Options(U seat,F append) const {
        if (!std::strcmp(Difficulty(seat),"Custom") || (Mix()>>(10+seat))%3==2) {
            append("aiarchetype",seat%2?"Aggressive":"Balanced");
            append("aibuildbonus",seat%2?"1.125":"0.75");
            append("airesourcebonus",seat%2?"0.8":"1.3");
        }
    }
};
inline Trial trial{};
inline std::string Localize(const char* table,const char* key) {
    Check(!std::strcmp(table,"skirmish_menu"));
    return std::string("loc_")+key;
}
inline void Item(U index,const std::string& text,const std::string& texture,U color) {
    if (index%Stride==Name) std::printf(" %x",color);
    if (text!="old") std::printf(" %u[%s]",index,text.c_str());
    if (!texture.empty()) std::printf(" %u{%s}",index,texture.c_str());
}
template<class T> int Run(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):4096;
    for (U i=0;i<count;++i) {
        trial={i};
        std::printf("%u",i);
        T engine;
        engine.Display();
        std::printf("\n");
    }
    return 0;
}
} // namespace skirmishroster
