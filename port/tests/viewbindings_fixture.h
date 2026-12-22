#pragma once
#include "viewowner_fixture.h"

namespace viewbindings {
using namespace viewowner;
inline constexpr char begin[]=R"(
    if i==0 then
        local old=import
        function import(name)
            local t=old(name)
            -- Bindings use fully initialized settings. The owner test separately
            -- checks the early exits with zeroed native storage.
            if name=='/lua/ui/controls/worldview.lua' and t and type(t.WorldViewParams)~='table' then
                return nil
            elseif name=='/lua/system/CameraDefaults.lua' and t and type(t.CurrentCameraDefaults)~='table' then
                return nil
            end
            return t
        end
    end
    result=''
    v=moho.UIWorldView
    function note(x)
        emit(' '..tostring(x))
    end
    layer={}
    assert(v)
    assert(type(v.__init)=='function')
    function layer:OnInit() emit('I') end
    note(select('#',v.__init({},top,'bad',1,true)))
    local name=({'WorldCamera','MiniMap','WORLDcamera','Camera_name_longer_than_a_word','Other'})[i%5+1]
    local a
    if i%8>=4 then a=v.__init(layer,top,name,i-12.75,true,'WorldCamera')
    elseif i%4==0 then a=v.__init(layer,top,name,i-12.75)
    elseif i%4==1 then a=v.__init(layer,top,name,i-12.75,false)
    elseif i%4==2 then a=v.__init(layer,top,name,i-12.75,true,'ignored',7)
    else a=v.__init(layer,top,name,i-12.75,false,'track camera with a very long name') end
    note(a==layer)
    note(v.IsInputLocked(layer))
    note(v.LockInput(layer))
    note(v.UnlockInput(layer))
    note(v.IsResourceRenderingEnabled(layer))
    note(v.EnableResourceRendering(layer,i%3==1))
    note(v.IsResourceRenderingEnabled(layer))
    note(v.GetsGlobalCameraCommands(layer,i%2==1)==layer)
    note(v.IsSimEnding(layer))
    note(v.SetHighlightEnabled(layer,i%5<3))
    note(v.SetMFDMovieIsPlaying(layer,i%4==3))
    note(v.ShowConvertToPatrolCursor(layer))
)";
inline constexpr char finish[]=R"(
    note(v.HasHighlightCommand(layer))
    note(v.GetJoystickAButtonOrder(layer))
    note(v.GetRightMouseButtonOrder(layer))
    if i%4<2 then
        note(v.EnteringSelectionWheel(layer)==layer)
        note(v.SelectionWheelDismissed(layer)==layer)
    end
    note(v.CameraReset(layer)==layer)
)";
inline constexpr char coords[]=R"(
    box(layer,i%7,i%4,i%199-20.75,i%333-24.125,.25)
    local scr=v.GetScreenPos(layer,actor)
    note(scr and scr[1])
    note(scr and scr[2])
    local pt=v.Project(layer,{i%431-25,i%109-.125,i%31+5.125})
    assert(v.UnProject==nil)
    local rw=UnProject(layer,{(i%79-1)*9.75,(i%51-4)*11.25})
    sx,sy,wx,wy,wz=pt[1],pt[2],rw[1],rw[2],rw[3]
    note(v.ZoomScale(layer,i%122-2.75,.375-i%113,(i%301-150)*2,i%7*20))
    note(v.SetSimIsEnding(layer))
    note(v.IsSimEnding(layer))
)";

struct Target {
    gpg::Vector3 position,box;
    bool visual;
    explicit Target(U i)
        : position{float(i%129)-.375f,float(i%11),float((i*31)%113)+7.25f},
          box(i%9==0?gpg::Vector3{-900,35,7}:gpg::Vector3{64,0,64}),visual(i%7!=0) {}
};

template<class Probe> void RunTest(Probe& host,unsigned n) {
    for (U i=0;i<n;++i) {
        host.Create(Plan{i});
        host.Run(begin);
        host.ClearHit();
        host.Run(finish);
        host.Camera();
        host.Run(coords);
        host.Trace();
        host.Release();
        std::puts("");
    }
}
} // namespace viewbindings
