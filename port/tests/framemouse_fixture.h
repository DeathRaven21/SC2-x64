#pragma once
#include "mousepick_fixture.h"

namespace mauitest {
struct MouseCase {
    U i;
    bool Disabled() const { return i%23==4; }
    bool Capture() const { return i%11==3; }
    bool Expired() const { return i%17==5; }
    bool HasWindow() const { return i%5!=4; }
    bool WrongRoot() const { return i%7==1; }
    bool SceneRelease() const { return i%4==0; }
    bool Hold() const { return i%7==4; }
    bool Drag() const { return i%6==1 || i%6==2; }
    U DragKey() const { return 1+(i/6)%3; }
    bool Track() const { return i%5<3; }
    bool Refresh() const { return i%4==2; }
    bool Keyboard() const { return i%4==3; }
    bool SceneKeyboard() const { return i%3==1; }
};
inline constexpr char mouseScript[]=R"(
label={}
assert(InternalCreateText(label,view)==label)
box(label,4,7,45,29,5)
moho.control_methods.DisableHitTest(view,false)
local function record(id,self,e)
    emit(id..e.Type..':'..e.KeyCode..','..e.MouseX..','..e.MouseY..','..e.WheelDelta..','..e.WheelRotation)
    emit(':'..tostring(e.Control==self))
    for _,name in {'Shift','Ctrl','Alt','Left','Middle','Right'} do emit(e.Modifiers[name] and '1' or '0') end
    emit('|')
end
function label:HandleEvent(e)
    record('L',self,e)
    return e.Modifiers.Alt
end
function view:HandleEvent(e) record('V',self,e) end
function label:OnLoseKeyboardFocus() emit('K') end
local old=import
function import(path)
    if path~='/lua/ui/uimain.lua' then return old(path) end
    return {OnMouseButtonPress=function(e)
        emit('P'..e.Type..':'..e.x..','..e.y..'|')
    end}
end
)";
inline void TraceMouse(int sender,U type,U x,U y,U rotation,U delta,U key,U flags,int target) {
    std::printf("M%d:%u,%x,%x,%d,%d,%d,%x,%d ",sender,type,x,y,int(rotation),int(delta),int(key),flags,target);
}
inline void Convert(int& x,int& y) {
    x-=11;y+=5;
    std::printf("W%d,%d ",x,y);
}
template<class Host> int FrameMouseCases(int argc,char** argv) {
    U n=argc>1?std::atoi(argv[1]):2048;
    Host host;
    host.Run(frameSetup);
    host.Open(1);
    host.Run(mouseScript);
    host.Setup();
    U state=0x9b6dc0;
    auto next=[&]() { state=state*1664525u+1013904223u;return state>>8; };
    for (U i=0;i<n;++i) {
        host.Run("result=''");
        for (U k=0;k<mousepick::count;++k) {
            host.layers.SetLayer(k,(i/13)%3!=0 && (i+k)%9!=0,(i+2*k)%7!=0);
            for (U j=0;j<mousepick::perLayer;++j) {
                int a=int(k*7+j*3),b=int(3*j);
                host.layers.Set(k*mousepick::perLayer+j,{a,b,a+30,b+29,j!=1,i%9==j,j==3});
            }
        }
        mousepick::Sample sample{int(i%13),int(next()%78)-17,int(next()%62)-15,next()%64};
        if (sample.message==12 || i%41==19) {
            sample.wheel=(int(i%5)-2)*120;
            sample.delta=120;
        }
        sample.skipped=i%31==27;
        std::printf("%u ",i);
        host.Submit(MouseCase{i},sample);
        std::printf("%s\n",host.Result().c_str());
    }
    host.End();
    return 0;
}
} // namespace mauitest
