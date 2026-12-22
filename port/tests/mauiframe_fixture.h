#pragma once
#include "maui_host.h"

namespace mauitest {
inline constexpr char frameSetup[]=R"(
local f=moho.frame_methods
local c=moho.control_methods
assert(f[1]==c)
local old=import
local function make()
    local t={}
    function t:OnInit() emit('i') end
    function t:OnDestroy() emit('d') end
    function t:OnFrame(dt) emit('root') end
    assert(InternalCreateFrame(t)==t)
    view=t
    return t
end
function import(path)
    if path=='/lua/maui/frame.lua' then
        return {Frame=fail and function() error('unavailable') end or make}
    end
    if path=='/lua/keymap/joyNames.lua' then return false end
    return old(path)
end
function measure()
    emit('|'..tostring(f.GetTopmostDepth(view)))
end
function build(i)
    index=i
    assert(c.NeedsFrameUpdate(view))
    assert(f.GetTargetHead(view)==0)
    assert(f.SetTargetHead(view,i*.75-96.125)==view)
    emit('h'..tostring(f.GetTargetHead(view)))
    emit('w'..tostring(view.Width())..','..tostring(view.Height()))
    assert(view.Left()==0 and view.Top()==0)
    view.Depth:SetValue(9999)
    controls={}
    local function add(j,parent)
        local t={}
        function t:OnDestroy() emit('d'..j) end
        function t:OnFrame(dt)
            emit('f'..j..':'..tostring(dt))
            if j==4 and math.mod(index,2)==0 then c.Destroy(self) end
            if j==5 and math.mod(index,3)==0 then c.Destroy(controls[1]) end
        end
        assert(InternalCreateText(t,parent)==t)
        c.SetName(t,'child'..j)
        c.SetNeedsFrameUpdate(t,math.mod(index+j,5)~=0)
        box(t,4*j,3*j,19,22,math.mod(j*index+2,43)*.25-12)
        controls[j]=t
    end
    add(1,view)
    add(2,controls[1])
    add(3,controls[1])
    add(4,view)
    add(5,view)
    add(6,view)
    if math.mod(index,5)==2 then c.Hide(controls[3]) end
    measure()
end
)";
template<class Host> int FrameCases(int argc,char** argv) {
    U n=argc>1?std::atoi(argv[1]):256;
    for (U i=0;i<n;++i) {
        Host host;
        host.Run(frameSetup);
        host.Open(i);
        char code[64];
        std::snprintf(code,sizeof code,"build(%u)",i);
        host.Run(code);
        if (i%64==0) host.LogTree();
        host.Update(.125f);
        host.Run("measure()");
        host.Update(.25f);
        host.Run("measure()");
        host.End();
        std::printf("%u %s\n",i,host.Result().c_str());
    }
    return 0;
}
} // namespace mauitest
