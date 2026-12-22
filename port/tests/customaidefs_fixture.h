#pragma once
#include "customaiwidgets_fixture.h"
namespace customaidefs {
using namespace customaiowners;
inline constexpr char setup[]=R"lua(
function import(path)
    assert(path=="/lua/ui/lobby/aitypes.lua")
    return {aioptions=options}
end
function LOC(s) return "<"..s..">" end
function configure(i)
    local profile={name="Profile",key="aitype",preset=false,type="ECAIT_Selection",
        default={1,2,3,4},selections={"A","B","C","D"},selectionkeys={"a","b","c","d","custom"},
        changed="Different",reloadrequest="preset"}
    local range={name="Range",key="scale",preset=true,type="ECAIT_Range",
        default={-0.25,0,0.5,1.25},selections={-0.5,1.5}}
    local choice={name="Choice",key="plan",preset=true,type="ECAIT_Selection",
        default={1,3,2,1},selections={"one","two","three"},selectionkeys={"k1","k2","k3"}}
    local edit={name="Later",key="next",preset=false,type="ECAIT_String",
        default={"first","second","third","longer fourth string"},reloadrequest="string"}
    local number={name="Amount",key="amount",preset=true,type="2",
        default={-5,-1,3.25,7},reloadrequest="number"}
    if math.floor(i/4)%2==1 then range.reloadrequest="range"; range.preset=false end
    if math.floor(i/8)%2==1 then choice.name="A much longer caption" end
    if math.floor(i/16)%2==1 then choice.reloadrequest="other";choice.changed="modified" end
    if math.floor(i/32)%2==1 then range.default[1]=-1;range.default[4]=2 end
    if math.floor(i/64)%2==1 then profile.reloadrequest="" end
    if math.floor(i/128)%2==1 then profile.type="Selection";range.type="Range" end
    options={{catname="Group",{profile,range}},{catname="Another",{choice}}}
    if i%3==1 then options[3]={edit,number} end
    if i%3==2 then options[2]={catname="Last category",{number,choice,edit}} end
    if math.floor(i/256)%2==1 then
        choice.reloadrequest="preset"; choice.changed="alternative"
    end
    if math.floor(i/512)%2==1 then
        number.preset=false; number.default[1]=i/1000; choice.default[4]=2.5
    end
    if math.floor(i/1024)%2==1 then
        range.name="a new name "..i
        range.selections={-0.25,1.75}; range.default[2]=i/5000
    end
    if math.floor(i/2048)%2==1 then
        local misc={name="Mixed",key="mixed",type="3",default={"a","b","c","d"}}
        options[1][1][3]=misc
        options[#options+1]={catname="No presets",{choice,range}}
    end
    if i%19==7 then options={} end
end
)lua";
struct Case : customaiwidgets::Case {
    int Level() const { return 1+int(i%4); }
    std::string Init() const { return "configure("+std::to_string(i)+")"; }
};
inline void Counts(int difficulty,int x,int y,U categories,U options,U layers,U elements,U requests) {
    std::printf(" diff%d xy%d,%d n%u+%u layers%u map%u+%u",difficulty,x,y,categories,options,layers,elements,requests);
}
template<class Probe> int Run(int argc,char** argv) {
    const U count=argc>1?U(std::atoi(argv[1])):512;
    Probe p;
    for (U i=0;i<count;++i) {
        std::printf("%u",i);
        p.Test(Case{{{i}}});
        std::puts("");
    }
    return 0;
}
} // namespace customaidefs