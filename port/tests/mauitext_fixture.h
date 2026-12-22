#pragma once
#include "mauieditdraw_fixture.h"

namespace mauitest {
inline constexpr char exercise[]=R"(
local f=moho.text_methods
assert(f[1]==moho.control_methods)
t={}
function t:OnInit() emit('I') end
function t:OnDestroy() emit('D') end
assert(InternalCreateText(t,root)==t)
assert(moho.control_methods.GetParent(t)==root)
local function push(v) emit('|') emit(tostring(v)) end
local function same(v) assert(v==t) end
local function flag(v) return math.mod(index,2*v)>=v end
local colors={'0088ff','ff00ff77','Red','blue','DarkSlateGray','badc0g','',123456,false}
box(t,10.75,-20.125,math.mod(index*47,181)+.625,math.mod(index*31,50)+.4375,2)
function metrics()
    push(t.TextAdvance())
    push(t.FontAscent())
    push(t.FontDescent())
    push(t.FontExternalLeading())
end
metrics()
same(f.SetText(t,37))
push(f.GetText(t))
push(f.GetStringAdvance(t,'hello'))
metrics()
same(f.SetNewFont(t,flag(16) and 'Courier New' or 'Arial',10.5+math.mod(index,10)))
metrics()
local texts={'', 'cool', 'A very long text with spaces', 'AVAV kerning', '\195\169l\195\168ve \230\159\145 main'}
same(f.SetText(t,texts[1+math.mod(index,5)]))
push(f.GetText(t))
push(f.GetStringAdvance(t,'Hello world!'))
metrics()
same(f.SetNewColor(t,colors[1+math.mod(index,9)]))
same(f.SetDropShadow(t,flag(1)))
same(f.SetNewClipToWidth(t,flag(2)))
same(f.SetCenteredHorizontally(t,flag(4)))
same(f.SetCenteredVertically(t,flag(8)))
)";
template<class Host> int TextCases(int argc,char** argv) {
    U n=argc>1?std::atoi(argv[1]):512;
    for (U i=0;i<n;++i) {
        Host host;
        char setup[80];
        std::snprintf(setup,sizeof setup,"root={} index=%u",i);
        host.Run(setup);
        host.Build();
        host.Run(exercise);
        geometry={};
        host.Render(Style{i});
        host.Run("metrics()");
        host.End();
        std::printf("%u %u %08x %s\n",i,geometry.count,geometry.h,host.Result().c_str());
    }
    return 0;
}
} // namespace mauitest
