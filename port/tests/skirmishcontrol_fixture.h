#pragma once
#include "mainmenu_fixture.h"

namespace skirmishcontrol {
using mainmenu::U;
using mainmenu::Check;
enum Id { Set=0,Player=4,Group=8,Seat=12,Ring=16,Context=20,Label=21,Count=22 };
constexpr auto script=R"(
function import(path)
 assert(path=='/lua/ui/frontendsettings.lua')
 return {frontend_settings={ui={skirmish_pos='default ring',skirmish_pos_focus='ring with focus'}}}
end
)";
inline std::string Name(U j) {
    auto row=std::to_string(j%4+1);
    if (j<Player) return "set"+row+"_bg";
    if (j<Group) return "p"+row+"_bg";
    if (j<Seat) return "g_name_"+row;
    if (j<Ring) return "p"+row+"_posbg";
    if (j<Context) return "topdown"+row+"_posbg";
    return j==Context?"g_context_a":"label_a_context";
}
struct Trial {
    U i;
    U Mix() const { return 0x9e3779b9u*i; }
    bool Host() const { return i&1; }
    bool Multiplayer() const { return i&2; }
    bool Has(U j) const { return i%3 || ((Mix()>>(j+1))&1); }
    bool Visible(U j) const { return (Mix()>>(j+3))&1; }
    bool Checked(U j) const { return (Mix()>>(j+5))&1; }
    U State(U j) const { return (Mix()>>(j+1))%3; }
    bool PlayerAt(U j) const { return !j || (Mix()>>(11+j))&1; }
    bool Human(U j) const { return !j || (Mix()>>(17+j))&1; }
    U Position(U j) const { return (Mix()>>(7+3*j))&3; }
    U Setting() const { return (i>>2)&3; }
    U Row() const { return 1+(i>>4)%4; }
};
inline Trial trial{};
inline std::string Loc(const char* table,const char* key) {
    std::printf(" {%s,%s}",table?table:"-",key);
    return std::string("label/")+key;
}
inline void Refresh(const char* name,U state) { std::printf(" %s=%u",name,state); }
inline char Texture(const std::string& path) {
    if (path.empty()) return '-';
    if (path=="default ring") return 'd';
    if (path=="ring with focus") return 'f';
    if (path=="/textures/ui/common/360/hd/skirmish/map_posbg_u.dds") return 'u';
    Check(path=="/textures/ui/common/360/hd/skirmish/map_posbg_o.dds");
    return 'o';
}
inline void Dump(U row,U focus,U mask,const std::string& label) {
    std::printf(" |%u/%u/%x/%s ",row,focus,mask,label.c_str());
}
template<class T> int Run(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):4096;
    for (U i=0;i<count;++i) {
        trial={i};
        std::printf("%u",i);
        T engine;
        engine.Setting(trial.Setting());
        engine.DumpState();
        engine.Select(trial.Row());
        engine.DumpState();
        engine.Select(1+trial.Row()%4);
        engine.DumpState();
        engine.Clear();
        engine.DumpState();
        std::printf("\n");
    }
    return 0;
}
} // namespace skirmishcontrol
