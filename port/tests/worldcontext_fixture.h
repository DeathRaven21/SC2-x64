#pragma once
#include "worldtarget_fixture.h"
#include <string>

namespace worldselect {
inline std::string ContextCatalog() {
    return std::string(targetRecords)+
        "RegisterUnitBlueprint{BlueprintId='launcher',Categories={'UNITLAUNCHER'}}\n";
}
inline void CheckContext(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"worldcontext line %d\n",line);std::abort(); }
}
constexpr const char* script=R"lua(
result=''
function import(path)
    if path=='/lua/user/prefs.lua' then
        return {GetOption=function(name)
            assert(name=='switch_right_click_behavior')
            result=result..'P'
            return switched
        end}
    end
    assert(path=='/lua/ui/game/commandmode.lua')
    return {GetCommandMode=function()
        result=result..'G'
        local values={
            {'',nil},{'order','RULEUCC_Move'},{'order','RULEUCC_Attack'},
            {'order','RULEUCC_Transport'},{'build','truck'},{'buildanchored','land'},
            {'build','missing'},{'ping',nil},{'other',nil}}
        return values[mode][1],{name=values[mode][2]}
    end}
end
)lua";
struct Context : TargetPlan {
    U keys,hover,owner,relation,mask,targetMask,state;
    bool separate=false,observer,valid,spacing,attached,damage,ignore,env,repair,capture;
    std::string init;
    explicit Context(U i) : TargetPlan(i) {
        U r=i*0x9e3779b9u+0x45067ccdu;r^=r>>16;
        auto bit=[&](U b) { return bool((r>>b)&1); };
        separate=i%3==1;
        observer=i%73==0;valid=i%23!=0;
        keys=(i%8)<<2;
        hover=i%3==0?45:i%3==1?42:~0u;
        types[3]=(i/3)%2?12:13;
        owner=(r>>12)%5;
        relation=owner<2?1:owner==2?2:0;
        spacing=bit(14);attached=bit(20)&&bit(18)&&bit(1);
        damage=bit(17);ignore=bit(11);env=bit(26)&&bit(13);
        repair=bit(15);capture=bit(16);
        state=(bit(5)?1u<<6:0)|(bit(6)?1u<<19:0)|(bit(7)?1u<<22:0);
        constexpr U choices[]={1,4,5,8,0x40,0x80,0x100,0x200,0x400,0x800000,0x400000,
            0x10000000,0x20000000,0x7fffffffu,0x401,0x209,0x40404d};
        mask=choices[r%(sizeof choices/sizeof(*choices))];targetMask=(r>>6)&0x300;
        target=i%8==0?3:i%19==0?0:2;
        if (i%8==0) {
            units[0].category=i%16==0?18:6;
            units[1].selected=false;
        }
        init="switched="+std::string(bit(10)?"true":"false")+
            ";mode="+std::to_string(i%11==0?1+(i/11)%9:1);
    }
};
template<class Driver,class Rules> void Contexts(Rules rules,U n) {
    Data grids;
    for (U i=0;i<n;++i) {
        Context p(i);
        grids.Apply(i);
        Driver driver(grids,rules);
        Show(i);
        driver.Apply(p);
        driver.Probe(p);
        std::putchar('\n');
    }
}
} // namespace worldselect
