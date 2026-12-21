#pragma once
#include "worldselect_fixture.h"
#include <string>

namespace worldselect {
constexpr const char* buttonScript=R"lua(
result=''
local mode,args
local function trace(s) result=result..s end
local function get()
    trace('/get')
    return mode,args
end
local function start(name,data)
    assert(name=='order')
    trace('/'..name..'/'..data.name)
    mode=name
    args=data
end
local function stop(clear)
    assert(clear==false)
    trace('/end')
    mode=nil
end
function import(path)
    assert(path=='/lua/ui/game/commandmode.lua')
    return {GetCommandMode=get,StartCommandMode=start,EndCommandMode=stop}
end
function seed(id,old)
    if id==1 then mode='order' args={name=old} end
    if id==2 then mode='build' args={name=old} end
    if id==3 then mode='order' args={name='RULEUCC_Move'} end
end
)lua";
inline void CheckButton(bool condition,int line=__builtin_LINE()) {
    if (!condition) { std::fprintf(stderr,"worldbuttons line %d\n",line);std::abort(); }
}

struct ButtonTest {
    U keys,id,button;
    bool valid;
    const char* command;
    std::string init;
    explicit ButtonTest(U i) {
        constexpr const char* names[]{"RULEUCC_Patrol","RULEUCC_Attack","RULEUCC_Reclaim","RULEUCC_Capture"};
        button=8+i%4;
        command=names[button-8];
        keys=i*31;
        valid=i%5!=2;
        id=i%7<4?~0u:i;
        init="seed("+std::to_string((i/4)%4)+",'"+command+"')";
    }
};

template<class Driver,class Rules> void Buttons(Rules rules,U n) {
    Data grids;
    for (U i=0;i<n;++i) {
        Plan p(i);
        for (U j=0;j<3;++j) p.units[j].selected=(i/16>>j)&1;
        Driver driver(grids,rules);
        driver.Apply(p);
        Show(i);
        driver.Press(ButtonTest(i));
        std::puts("");
    }
}
} // namespace worldselect
