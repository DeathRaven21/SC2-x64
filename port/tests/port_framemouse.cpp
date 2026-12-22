#include "mauiframe_native.h"
#include "mauimouse_native.h"
#include "framemouse_fixture.h"
#include "../src/moho/MauiDragger.h"
#include "../src/moho/MauiInputCapture.h"

namespace mauitest {
struct Native : FrameRoot {
    mousepick::Layers layers;
    MauiMouseHost host;
    MauiSceneTarget scenes[mousepick::count*mousepick::perLayer];
    CMauiControl* label=nullptr;
    bool tracking=false;
    int x=0,y=0;
    int ControlId(CScriptObject* item) {
        Check(!item || item==frame.get() || item==label);
        return item==frame.get()?1:item==label?2:0;
    }
    void Trace(int id,const MauiEvent& e) {
        TraceMouse(id,e.type,Bits(e.x),Bits(e.y),e.wheelRotation,e.wheelDelta,e.keyCode,e.modifiers,
                   ControlId(e.control.Get()));
    }
    struct Drag : IMauiDragger {
        Native* host=nullptr;
        void OnMove(const MauiEvent& e) override { host->Trace(-2,e); }
        void OnRelease(const MauiEvent& e) override { host->Trace(-3,e); }
        void OnCancel() override { std::printf("cancel "); }
    } drag;
    void Setup() {
        drag.host=this;
        label=frame->Next(frame.get());
        Check(label && &frame->Input().Frame()==frame.get());
        host.scenes=layers.stack;
        for (U i=0;i<std::size(scenes);++i) {
            scenes[i].handle=[this,i](const MauiEvent& e) { Trace(i,e);return true; };
            scenes[i].onLoseKeyboardFocus=[]() { std::printf("lose "); };
            scenes[i].onKeyboardFocusChange=[]() { std::printf("change "); };
        }
        frame->Input().joystickFocus=scenes+1;
        scenes[1].mode=2;
        Check(frame->Input().joystickFocus==scenes+1 && frame->Input().joystickFocus->mode==2);
        frame->Input().joystickFocus=nullptr;
        host.resolve=[this](ui::Element& e) { return scenes+layers.Id(&e); };
        host.trackMotion=[this](){ return tracking; };
        host.onMotion=[](float a,float b) { std::printf("move %x,%x ",Bits(a),Bits(b)); };
        host.position=[this](){ return std::pair{x+.75f,y-.25f}; };
        frame->Input().capture=[](bool active) { std::puts(active?"capture":"release"); };
    }
    void End() {
        // A failing notification must leave the Lua stack intact and the
        // original button delivery active. Use an empty host for this case.
        auto& input=frame->Input();
        input.disabled=false;
        for (auto& scene:scenes) scene.handle={};
        Run("result='' function import() return {OnMouseButtonPress=function() error('failed') end} end");
        MauiMouseEvent down{MauiMouseMessage::RightDown,-7,-5};
        input.HandleMouse(down,{});
        Check(!lua_gettop(vm.Get()) && Result().find("VButtonPress:3,-7,-5")!=std::string::npos);
        FrameRoot::End();
    }
    void Submit(MouseCase t,mousepick::Sample sample) {
        tracking=t.Track();
        x=sample.x;y=sample.y;
        host.screenToClient=t.HasWindow()?Convert:nullptr;
        auto& input=frame->Input();
        input.disabled=t.Disabled();
        host.sceneRoot=t.WrongRoot()?nullptr:frame.get();
        host.releaseTarget=t.SceneRelease()?scenes+1:nullptr;
        if (t.SceneKeyboard()) scenes[2].AcquireKeyboardFocus();
        if (t.Keyboard()) MAUI_SetKeyboardFocus(label,true);
        if (t.Capture() || t.Expired()) MAUI_InputCaptures().Add(t.Expired()?nullptr:label);
        if (t.Hold() && t.HasWindow()) input.CapturePointer(true);
        if (t.Drag()) {
            MauiEvent event;
            event.keyCode=t.DragKey();
            MAUI_SetDragger(nullptr,&drag,&event);
        }
        auto m=mousepick::Mouse(sample);
        input.HandleMouse(m,host);
        if (t.Refresh()) input.RefreshHover(host);
        auto* scene=input.HoveredScene();
        std::printf("%d %d %d %d ",m.skipped,ControlId(input.HoveredControl()),scene?int(scene-scenes):-1,
                    input.HasCapture());
        MAUI_SetDragger(nullptr,nullptr,nullptr);
        MAUI_InputCaptures().Clear();
        MAUI_SetKeyboardFocus(nullptr,true);
        scenes[2].AbandonKeyboardFocus();
        Check(!MAUI_SceneKeyboardFocus());
    }
};
} // namespace mauitest
int main(int argc,char** argv) {
    using namespace mauitest;
    {
        MauiSceneTarget temporary;
        temporary.AcquireKeyboardFocus(false);
    }
    Check(!MAUI_SceneKeyboardFocus() && MAUI_BlocksKeyDown());
    return FrameMouseCases<Native>(argc,argv);
}
