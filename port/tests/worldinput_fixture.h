#pragma once
#include "worldselect_fixture.h"
#include <string>

namespace worldselect {
inline void VerifyInput(bool ok,int line=__builtin_LINE()) {
    if (!ok) {std::fprintf(stderr,"world input line %d\n",line);std::abort();}
}
inline std::string InputCatalog() {
    std::string s=records;
    s.insert(s.find("'REBUILDER'"),"'ESCAPEPOD',");
    return s;
}
constexpr const char* inputScript=R"lua(
world={}
result=""
function import(path)
    if path=='/lua/ui/uimain.lua' then
        return {StopCursorText=function() result=result..'S' end}
    end
    assert(path=='/lua/ui/game/commandmode.lua')
    return {
        GetCommandMode=function()
            result=result..'G'
            if active then return 'order',{name='RULEUCC_Move'} end
        end,
        EndCommandMode=function(clear) assert(clear==false);result=result..'E' end
    }
end
)lua";
struct Release : Plan {
    U hover,keys,press,observer;
    bool mode,captured,areaSelection;
    explicit Release(U i) : Plan(i) {
        U seed=i*0x9e3779b9u;seed^=seed>>16;
        mode=seed&1;captured=i%7==0;areaSelection=i%11==0;
        observer=i%17==0?1:i%19==0?2:0;
        press=i%5==0?6:5;
        keys=(i%7==6)?(seed%3):3;
        hover=i%23==0?~0u:i%29==0?400:42;
        types[0]=i%2?10:4;
        for (U j=0;j<3;++j) {
            auto& u=units[j];
            u.queued=true;u.count=0;u.factory=false;
            u.category=(seed&(1u<<(5+j)))?3:1;
            u.selected=seed&(1u<<(9+j));
            if (i%5!=j) u.orders[u.count++]=0;
            u.orders[u.count++]=1;
        }
    }
};
template<class Driver,class Rules> void Releases(Rules rules,U n) {
    Data grids;
    for (U i=0;i<n;++i) {
        Release p(i);
        grids.Apply(i);
        Driver d(grids,rules);
        d.Apply(p);
        Show(i);
        d.Run(p);
        std::puts("");
    }
}
} // namespace worldselect
