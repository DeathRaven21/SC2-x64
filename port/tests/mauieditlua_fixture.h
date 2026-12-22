#pragma once
#include "maui_host.h"

namespace mauitest {
inline constexpr char exercise[]=R"(
local f=moho.edit_methods
assert(f[1]==moho.control_methods)
local e={}
function e:OnInit() emit('I') end
function e:OnTextChanged(t,old)
    emit('T('..t..'/'..old..')')
    if t=='again' then f.SetText(self,'nested') end
end
function e:OnKeyboardFocusChange() emit('K') end
function e:OnDestroy() emit('D') end
assert(InternalCreateEdit(e,root)==e)
assert(moho.control_methods.GetParent(e)==root)
box(e,5,6,900,20,2)
local function push(v) emit('|') emit(tostring(v)) end
local function same(v) assert(v==e) end
local colors={'0088ff','ff00ff77','Red','blue','DarkSlateGray','badc0g','',123456,false}
local function color(n) return colors[1+math.mod(index+n,9)] end
same(f.SetNewFont(e,math.mod(index,2)==0 and 'Courier New' or 'Arial',10.5+math.mod(index,10)))
push(f.GetFontHeight(e))
push(f.GetStringAdvance(e,'Hello world!'))
same(f.SetNewForegroundColor(e,color(0)))
push(f.GetForegroundColor(e))
same(f.ShowBackground(e,false))
push(f.IsBackgroundVisible(e))
same(f.SetNewBackgroundColor(e,color(1)))
push(f.IsBackgroundVisible(e))
push(f.GetBackgroundColor(e))
same(f.SetNewHighlightForegroundColor(e,color(2)))
same(f.SetNewHighlightBackgroundColor(e,color(3)))
push(f.GetHighlightForegroundColor(e))
push(f.GetHighlightBackgroundColor(e))
same(f.SetDropShadow(e,index>7))
same(f.SetNewCaretColor(e,color(4)))
push(f.GetCaretColor(e))
same(f.SetCaretCycle(e,index*.03125,color(5),color(6)))
same(f.SetText(e,'again'))
push(f.GetText(e))
same(f.SetText(e,37))
push(f.GetText(e))
same(f.SetMaxChars(e,math.mod(index,17)-3.5))
push(f.GetMaxChars(e))
same(f.SetText(e,'\195\169l\195\168ve \230\159\145 main'))
push(f.GetText(e))
same(f.SetCaretPosition(e,math.mod(index,13)+.7))
push(f.GetCaretPosition(e))
same(f.ShowCaret(e,index>31))
push(f.IsCaretVisible(e))
same(f.DisableInput(e))
push(f.IsEnabled(e))
same(f.AcquireFocus(e))
push(f.IsCaretVisible(e))
same(f.EnableInput(e))
push(f.IsEnabled(e))
same(f.AcquireFocus(e))
push(f.IsCaretVisible(e))
same(f.AbandonFocus(e))
push(f.IsCaretVisible(e))
same(f.ClearText(e))
push(f.GetText(e))
push(f.GetCaretPosition(e))
view=e
)";
inline void Style(U minAlpha,U maxAlpha,U cycle,bool shadow) {
    std::printf(" %u,%u,%08x,%d\n",minAlpha,maxAlpha,cycle,shadow);
}

template<class Host> int LuaEditCases(int argc,char** argv) {
    U n=argc>1 ? std::atoi(argv[1]):512;
    for (U i=0;i<n;++i) {
        Host host;
        char setup[128];
        std::snprintf(setup,sizeof setup,"root={} index=%u",i);
        host.Run(setup);
        host.Build();
        host.Run(exercise);
        host.Trace();
        host.End();
        std::printf("%s\n",host.Result().c_str());
    }
    return 0;
}
} // namespace mauitest
