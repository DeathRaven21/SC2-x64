#pragma once
#include "researchpanel_fixture.h"
#include <cstdio>
#include <cstring>
#include <string>

namespace researchrollover {
using researchpanel::U;
struct Plan : researchpanel::Plan {
    explicit Plan(U i):researchpanel::Plan(i) {}
    bool Pad() const { return index&1; }
    bool Visible() const { return index&2; }
    bool Active() const { return index&4; }
    int Left() const { return int(index%233)-100; }
    int Top() const { return int(index%173)-30; }
    int Width() const { return 23+int(index%25); }
    int Height() const { return 13+int(index%7); }
};
constexpr const char* controls[]{
    "alpha","beta","choice","over_alpha","over_beta","over_choice",
    "tip_bg_available","tip_bg_locked","tip_bg_purchased","label_research_name",
    "label_tooltip","label_research_cost","ttip_bg","ttip_cost","ttip_title",
    "ttip_type","ttip_descript","ttip_affects","g_prereq","ttip_prerequisite",
    "g_usage_cost","ttip_usage_val"
};
constexpr unsigned background=12,count=sizeof controls/sizeof *controls;
constexpr const char* script=R"lua(
function LOC(s) return "L:"..s end
UIRegisterResearchBuff("bonus",{power={Add=0.375}})
function details(i)
    local a,b,c=ResearchDefinitions.alpha,ResearchDefinitions.beta,ResearchDefinitions.choice
    a.INFO="Boost <bonus,power,Percentage> percent"
    b.INFO="One line"
    c.INFO="Two <bonus,power> tags"
    if i%3==0 then c.INFO=nil end
    if i%5==0 then c.NAME=nil end
    if i%4==0 then c.tip_type="" end
    a.tip_type="Area"
    b.tip_type="Target"
    b.tip_affects="Tank"
    c.tip_affects=i%4==2 and "" or "All nearby targets"
    b.tip_usage_cost=0
    a.tip_usage_cost=25+i%91
    if i%5==0 then c.tip_usage_cost=-1 end
    c.PREREQUISITES=({"alpha,beta"," alpha,beta ","beta","alpha",""," "})[i%7+1]
    if i%11==0 then a.PREREQUISITES=nil end
    if i%13==1 then b.BOOSTS[2]=nil end
end
)lua";
inline void Check(bool condition,int line=__builtin_LINE()) {
    if (!condition) {std::fprintf(stderr,"research rollover %d\n",line);std::abort();}
}
inline std::string Local(const char* table,const char* key) {
    Check(std::string(table)=="research_tip");
    return std::string("ui.")+key;
}
inline void Label(const char* name,const std::string& value) {
    std::printf(" %s=[%s]",name,value.c_str());
}
inline void State(bool visible,U flags,int x0,int y0,int x1,int y1) {
    std::printf(" %d.%x(%d,%d,%d,%d)",visible,flags,x0,y0,x1,y1);
}
inline void Shown() { std::printf(" show"); }
template<class T> int Run(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):128;
    for (U i=0;i<n;++i) {
        Plan p(i);
        T fixture(p);
        std::printf("%u",i);
        fixture.Enter((i+1)%3);
        fixture.Enter((i+2)%3);
        fixture.Enter(i%3);
        fixture.LoseFocus();
        fixture.Enter(0);
        std::puts("");
    }
    return 0;
}
}
