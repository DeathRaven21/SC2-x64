#pragma once
#include "researchpanel_fixture.h"
#include <cstring>
#include <map>

namespace researchcontrols {
using researchpanel::U;
inline bool styled=false;
struct Plan : researchpanel::Plan {
    explicit Plan(U i):researchpanel::Plan(i) {}
    int Left() const { return int(index%29)-10; }
    int Top() const { return int(index%73)-30; }
    int Width() const { return 1000+int(index%90); }
    int Height() const { return 600+int(index%77); }
    bool Pad() const { return index&1; }
    std::string Change() const { return "populate("+std::to_string(index)+(styled?",true)":",false)"); }
};
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"research controls %d\n",line);std::abort(); }
}
constexpr const char* script=R"lua(
function import(path)
    assert(path=="/lua/ui/game/research/research_grid.lua")
    return _G
end
function populate(i,styled)
    local function layout(n)
        return {element_width=n,element_height=n+5,grid_unit_width=n+10,
            grid_unit_height=n+15,icon_width=n-6,icon_height=n-3}
    end
    local items=research_layout.UEF_LAND
    items.alpha.icon="/alpha.dds"
    items.beta.icon=i%3==0 and "" or "/beta.dds"
    items.choice.icon=i%4==0 and "relative.dds" or "/long/icon/choice.dds"
    if i%5==0 then items.alpha.icon_jp="/alpha_jp.dds" end
    if i%5==1 then items.beta.icon_jp="" end
    if styled then
        items.beta.icon_jp=nil
        items.beta.icon="/beta.dds"
        items.choice.icon="/long/icon/choice.dds"
    end
    items.beta.row=i%4+1
    items.choice.col=3+i%3
    if i%5==2 then items.beta.col=1;items.beta.row=3 end
    local selected=({"alpha","beta","choice","missing"})[1+i%4]
    if i%7==0 then selected=nil end
    if i%7==1 then ResearchDefinitions.choice.PREREQUISITES="alpha,beta"
    elseif i%7==2 then ResearchDefinitions.choice.PREREQUISITES="beta" end
    frames.over="/violet.dds"
    frames.disabled="/dim.dds"
    research_grid={
        pc_researchtree=layout(27+i%35),x360_researchtree=layout(50+i%16),
        level_label_x_offset=i%16-9,level_label_y_offset=i%23-11,
        grid_line_height=i%21+2,level_label_font="label",
        grid_line_texture_active="/active.dds",grid_line_texture_inactive="/inactive.dds",
        initial_research={UEF_LAND=selected},state_colors={researched="ff882233",unresearched="ffeeddcc",
            unavailable="88776655",disabled="ffaa2211",locked="99883311"},
        button_images={pc=frames,x360=frames},sounds={rollover="button_roll"}}
end
)lua";
inline void Dump(const char* name,int x0,int x1,int y0,int y1,int rank,unsigned id,bool parent,
                 bool visible,bool skip,bool secondary,float rotation,const std::string& path) {
    unsigned bits;
    std::memcpy(&bits,&rotation,4);
    std::printf(" %s(%d,%d,%d,%d;%d.%u.%d%d%d%d.%08x)%s",
                name,x0,x1,y0,y1,rank,id,parent,visible,skip,secondary,bits,path.c_str());
}
inline void FocusName(const char* key) { std::printf(" focus:%s",key); }
inline void Tooltip(const char* key) { std::printf(" tip:%s",key); }
inline void Color(U tint) { std::printf(" tint:%08x",tint); }
inline void Enabled(bool on) { std::printf(" enabled:%u",unsigned(on)); }
template<class T> int Execute(int argc,char** argv,bool paint) {
    styled=paint;
    unsigned n=argc>1?unsigned(std::atoi(argv[1])):256;
    for (U i=0;i<n;++i) {
        Plan p(i);
        std::printf("%u.%d",i,styled);
        {
            T client(p);
            client.Build(false,false);
            client.Build(true,false);
            client.Build(true,true);
        }
        std::puts("");
    }
    return 0;
}
}
