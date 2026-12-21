#pragma once
#include "worldinput_fixture.h"

namespace worldselect {
constexpr const char* padScript=R"lua(
local fallback=import
function import(path)
    if path=='/lua/user/prefs.lua' then return {GetFromCurrentProfile=function() end} end
    local t=fallback(path)
    local getter=t.GetCommandMode
    if getter then t.GetCommandMode=function()
        local m,d=getter()
        if style==2 then return 'order',{name='RULEUCC_Attack'} end
        if style==3 then return 'build',{name='ground'} end
        if style==4 or style==5 then return end
        return m,d
    end end
    t.StartCommandMode=function(mode,args)
        assert(mode=='order')
        result=result..'/'..args.name
    end
    t.OnCommandIssued=function() result=result..'I' end
    return t
end
)lua";
struct PadPlan : Plan {
    U button,style,mods,mask,caps[3],common=~0u;
    bool mode,right,armed,visible,suppressed,accept,rotation,cue,group;
    bool target,match,area,allow,first,second,third,secondOn,thirdOn;
    std::string init;
    explicit PadPlan(U i) : Plan(i) {
        U seed=i*0x9e3779b9u;seed^=seed>>16;
        button=i%14;
        style=i/14%8;
        mods=(seed>>24)&3;
        mode=seed&1;right=seed&2;armed=seed&4;
        visible=seed&8;suppressed=seed&16;accept=seed&32;rotation=seed&64;
        cue=seed&128;group=seed&256;mask=(seed>>9)&7;
        target=seed&4096;match=seed&8192;area=(seed>>14)%5==1;allow=seed&32768;
        first=seed&65536;second=seed&131072;third=seed&262144;
        secondOn=seed&524288;thirdOn=seed&1048576;
        init="style="+std::to_string(style)+(mode?" active=true":" active=false");
        if (style==3) area=true;
        for (U j=0;j<3;++j) {
            auto& u=units[j];
            u.queued=true;u.count=0;u.dead=false;u.factory=false;u.category=1;
            u.selected=mask&(1u<<j);
            caps[j]=(seed^(0x8caf9c57u*j))&0x400094;
            if (j==2) caps[j]=0x400094;
            if (u.selected) common&=caps[j];
        }
    }
    bool Shortcut(U slot,const char* key,U commonMask) const {
        VerifyInput(slot<4 && mask && common==commonMask);
        Show(slot);std::printf("%s ",key);Show(commonMask);
        constexpr U bits[]{0x10,0x400000,0x80,4};
        return allow && (commonMask&bits[slot]);
    }
};
template<class Driver,class Rules> void PadTests(Rules rules,U n) {
    Data grids;
    for (U i=0;i<n;++i) {
        PadPlan p(i);
        grids.Apply(i);
        Driver d(grids,rules);
        d.Apply(p);
        Show(i);
        d.Run(p);
        std::puts("");
    }
}
} // namespace worldselect
