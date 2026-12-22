#pragma once
#include "summarymenu_fixture.h"
#include <string>
#include <vector>

namespace summarydata {
using summarymenu::U;
using summarymenu::Check;
constexpr int rows=8,count=rows*3+1;
inline std::string Control(int j) {
    if (j==count-1) return "summ_objtitle";
    std::string n=std::to_string(j/3+1);
    if (j%3==0) return "g_obj_"+n;
    return "obj_"+n+(j%3==1?"_label":"_check");
}
inline const char* lookup(const char* key) {
    std::printf(" text%s",key);
    return !std::strcmp(key,"objectives_prefix")?"Accomplished ":"objectives in all";
}
inline constexpr char setup[]=R"lua(
function LOC(s) return "loc("..s..")" end
function import(path)
    assert(path=='/lua/user/prefs.lua')
    return {GetCurrentProfile=function() return profile end}
end
function MapCase(i)
    local skip=({true,false,0,'yes'})[i%6+1]
    local campaign={marker=i*3+1}
    if i%11==3 then campaign=nil end
    profile={campaign=campaign,NoNis=skip}
    if i%13==9 then profile=nil end
    local level=({1,2,3,-5,2.75,'3',0})[i%8+1]
    scenario={name=(i%3==1 and 'operation_with_very_long_name_' or 'op_')..i,
              Options={Difficulty=level}}
end
)lua";
struct Trial {
    U i;
    bool Pad() const { return i&1; }
    int Goals() const { return int(i/2%15); }
    int Scroll() const { return int(i/5%10); }
    bool Has(int j) const { return (i+j*11)%17!=0; }
    std::string Title(int n) const {
        return (i%9?"destroy_":"destroy_the_long_named_target_")+std::to_string(n);
    }
    const char* Complete(int n) const {
        constexpr const char* choices[]{"complete","incomplete","COMPLETE","Complete","complete.","","complete"};
        return choices[(i+n*3)%7];
    }
    std::string Script() const { return "MapCase("+std::to_string(i)+")"; }
};
inline void Profile(const char* op,int level,bool skip,int marker) {
    std::printf(" %s.%d.%d.%d",op,level,skip,marker);
}
template<class Backend> int Run(int argc,char** argv) {
    Backend subject;
    U n=argc>1?U(std::atoi(argv[1])):512;
    for (U i=0;i<n;++i) {
        std::printf("%u",i);
        subject.Test(Trial{i});
        std::puts("");
    }
    return 0;
}
} // namespace summarydata
