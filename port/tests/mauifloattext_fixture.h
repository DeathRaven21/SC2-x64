#pragma once
#include "mauieditdraw_fixture.h"

namespace mauitest {
inline constexpr char createFloat[]=R"(
local f=moho.floattext_methods
assert(f[1]==moho.text_methods)
t={}
function t:OnInit() emit('I'..tostring(self.FontAscent())) end
function t:OnDestroy() emit('D') end
function t:OnFrame() emit('F') end
assert(InternalCreateFloatText(t,root,'Arial',12.5+math.mod(index,8))==t)
function init()
    local colors={'Blue','FFCC1122','yellow','badc0g',false}
    local velocity={math.mod(index,11)*.67-8,math.mod(index,17)*-.29,43}
    local pos={76+math.mod(index,2)*.321,5+math.mod(index,29),87+index*.117}
    local xmin=51-index*.329
    local xmax=2+index*.123
    local duration=2.75+math.mod(index,9)*.5
    assert(f.SetFloatText(t,'Float # '..index,velocity,pos,duration,xmin,xmax,colors[1+math.mod(index,5)],'ignored',99)==t)
    emit('|'..tostring(t.TextAdvance()))
end
init()
assert(f.SetFloatFont(t,'Courier New',13.8+math.mod(index,7))==t)
assert(f.SetNewClipToWidth(t,math.mod(index,2)==1)==t)
)";
template<class Host> int FloatCases(int argc,char** argv) {
    U n=argc>1 ? std::atoi(argv[1]):512;
    for (U i=0;i<n;++i) {
        Host host;
        char setup[80];
        std::snprintf(setup,sizeof setup,"root={} index=%u",i);
        host.Run(setup);
        host.Build();
        host.Run(createFloat);
        geometry={};
        host.Open(Style{i});
        host.Step(.3125f);
        if (i&4) host.Run("init()");
        host.Step(1.25f);
        host.Step(1.125f);
        host.Step(8);
        host.End();
        std::printf("%u %u %08x %s\n",i,geometry.count,geometry.h,host.Result().c_str());
    }
    return 0;
}
} // namespace mauitest
