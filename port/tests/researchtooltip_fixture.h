#pragma once
#include <cstdio>
#include <cstdlib>
#include <string>

namespace tooltip {
constexpr const char* script=R"lua(
function doscript(path)
    assert(path=='/lua/user/ResearchBuffAccess.lua')
    local fields={Health={Mult=0.15},Radar={Add=11},Speed={Mult=-0.125},Empty={}}
    assert(UIRegisterResearchBuff('RB_ARMOR',fields)==fields)
    assert(UIRegisterResearchBuff('RB_ARMOR',{Health={Mult=9}}))
    entries={}
    for i=1,19 do
        entries[i]={Mult=0}
        UIRegisterResearchBuff('RB_EXTRA_DAMAGE_'..i,{Damage=entries[i]})
    end
end
function set(i)
    for k,v in ipairs(entries) do v.Mult=((k*71+i*13)%405-200)/128 end
end
)lua";

template<class Client> int Run(int argc,char** argv) {
    int n=argc>1?std::atoi(argv[1]):512;
    Client view;
    view.Setup();
    const char* modes[]={"",",",",Percentage",",PercentageNegative",",percentage",
                         ",percentagenegative",",PERCENTAGE",",Unit",",Percentage,raw"};
    for (int i=0;i<n;++i) {
        auto ordinal=std::to_string(i);
        view.Script("set("+ordinal+")");
        const auto name=std::string("RB_EXTRA_DAMAGE_")+std::to_string(i%19+1);
        const auto entry="<"+name+",Damage"+modes[i%9]+">";
        std::string line;
        switch (i%7) {
        case 0: line=entry; break;
        case 1: line="Damage "+entry+"%, health <RB_ARMOR,Health,Percentage>%."; break;
        case 2: line="<RB_ARMOR,Radar> "+entry; break;
        case 3: line=entry+entry+" end"; break;
        case 4: line="plain text"; break;
        case 5: line="<RB_ARMOR,Speed,PercentageNegative>% "+entry; break;
        default:line="empty=<RB_ARMOR,Empty>, raw "+entry; break;
        }
        std::printf("%d %s\n",i,view.Expand(line).c_str());
    }
    return 0;
}
} // namespace tooltip
