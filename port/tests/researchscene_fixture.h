#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

namespace researchscene {
using U=std::uint32_t;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"research scene line %d\n",line);std::abort(); }
}
constexpr const char* actions[]{"CloseResearchMenu","JoystickButtonHandler","JoystickNavHandler",
    "SetResearchUnitType","AttemptResearch","ResearchRollover","ResearchRolloff",
    "ResearchPreviousFaction","ResearchNextFaction"};
constexpr const char* script=R"lua(
local function layout(w)
    return {element_width=w,element_height=w+1,grid_unit_width=w+3,grid_unit_height=w+4}
end
local function frames(s)
    return {up_researched=s.."0",down_researched=s.."1",up_unresearched=s.."2",down_unresearched=s.."3",
        up_unavailable=s.."4",down_unavailable=s.."5",up_locked=s.."6",down_locked=s.."7",
        over=s.."8",disabled=s.."9"}
end
definitions={ResearchDefinitions={alpha={NAME="Alpha",COST=3,PREREQUISITES=""},beta={NAME="Beta",COST=9}}}
layouts={research_layout={UEF_LAND={alpha={col=1,row=1,icon="fallback.dds",icon_jp="localized.dds"}}}}
research_grid={pc_researchtree=layout(35),x360_researchtree=layout(52),
    initial_research={tag="first"},state_colors={researched="ffffffff",unresearched="88888888",
        unavailable="77777777",disabled="55555555",locked="88888888"},sounds={buy="bling"},
    grid_line_texture_active="on",grid_line_texture_inactive="off",
    level_label_font="title",grid_line_height=24,level_label_x_offset=0,level_label_y_offset=0,
    button_images={pc=frames("pc"),x360=frames("controller_")}}
function doscript(path,env)
    if path=="/lua/sim/Research.lua" then env.ResearchDefinitions=definitions.ResearchDefinitions
    elseif path=="/lua/ui/game/research/research_layout.lua" then env.research_layout=layouts.research_layout
    else assert(path=="/lua/user/ResearchBuffAccess.lua" and not env) end
end
function import(path) assert(path=="/lua/ui/game/research/research_grid.lua") return _G end
)lua";
struct Plan {
    U index;
    bool Controller() const { return index&1; }
    bool Visible() const { return index&2; }
    bool Active() const { return index&4; }
    bool Button() const { return index&8; }
    bool Army() const { return index&16; }
    bool Radio() const { return index&32; }
    bool Secondary() const { return index&64; }
    bool SecondaryActive() const { return index&128; }
    int Faction() const { return int((index/2)%4); }
    const char* Locale() const { return index%3==0?"jp":index%3==1?"US":"fr"; }
    std::string Change() const {
        auto i=std::to_string(index);
        return "a=layouts.research_layout.UEF_LAND.alpha; a.icon='i"+i+
            "'; a.icon_jp='j"+i+"';"+(index%7==0?"a.icon_jp='';":"")+
            (index%11==0?"a.icon=nil;":"")+(index%5==0?"research_grid.button_images.pc.over='';":"");
    }
};
inline void Load(const char* alias,const char* path) { std::printf("load:%s=%s ",alias,path); }
inline void Hide(U id) { std::printf("hide:%u ",id); }
inline void Show(U id) { std::printf("show:%u ",id); }
inline void Remove(const char* alias) { std::printf("remove:%s ",alias); }
constexpr const char* names[]{"rg_unit_type","g_faction","g_factionswitch","faction","faction_fsw","label_research_points"};
inline void Focus(bool group) { std::printf("F%u ",unsigned(group)); }
inline void Gesture(bool allow) { std::printf("G%u ",unsigned(allow)); }
inline void Map(bool allow) { std::printf("M%u ",unsigned(allow)); }
inline void EndCommand() { std::printf("end "); }
inline void HideObjective() { std::printf("obj "); }
inline void Prices() { std::printf("prices "); }
inline void Rebuild() { std::printf("rebuild "); }
inline void Tooltip() { std::printf("tip "); }
inline void Image(const char* path) { std::printf("%s ",path); }
inline void State(bool visible,bool tip,bool open,bool allow,bool navigation,bool active,
                  bool permitted,bool secondary,const char* faction,const std::string& points) {
    std::printf("%d%d%d%d%d%d%d%d.%s.%s ",visible,tip,open,allow,navigation,active,
                permitted,secondary,faction,points.c_str());
}
template<class Client> void Visibility(Client& c,Plan p) {
    c.Request(true,false,false,false);                                        // before first update
    c.Ready(float(p.index%120)+.625f);
    c.Ready(float(p.index%120)+.875f);
    c.Request(true,false,false,true);
    c.Request(true,false,false,false);
    c.Request(false,(p.index&256)!=0,false,false);
    c.Request(true,false,true,true);
    c.Request(true,true,false,true);
    c.Request(true,false,false,false);
    c.Request(true,false,true,false);
    c.Request(false,false,false,false);
}
inline void Over() { std::printf("over "); }
inline void Output(bool mainHidden,bool tipHidden,unsigned registered,bool owner,bool checked,
                   int selection,const char* tab,const char* faction,int width,
                   const std::vector<std::string>& queued) {
    std::printf("%d.%d.%u.%d.%d.%d.%s.%s.%d ",mainHidden,tipHidden,registered,owner,
                checked,selection,tab,faction,width);
    for (auto& entry:queued) std::printf("%s ",entry.c_str());
}
template<class Client> int Execute(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):256;
    for (U i=0;i<n;++i) {
        std::printf("%u ",i);
        Client client{Plan{i}};
        client.Initialize();
        for (auto key:{0,1,2}) {
            std::printf("%d ",client.Dispatch(5,key,1,2));
            std::printf("%d ",client.Dispatch(0,key,key?16:13,key==2?2:3));
        }
        Visibility(client,Plan{i});
        client.Shutdown();
        std::puts("");
    }
    return 0;
}
} // namespace researchscene
