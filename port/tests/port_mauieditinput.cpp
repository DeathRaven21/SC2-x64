#include "mauiedit_native.h"
#include "mauieditinput_fixture.h"
#include "../src/moho/AppWindow.h"
#include "../src/moho/MauiControlLua.h"

namespace mauitest {
using namespace Moho;
struct Host : AppWindowHost {
    bool FormatAvailable(U f) override { return clip.Has(f); }
    bool OpenClipboardFor(Handle h) override { return clip.Begin(U(h)); }
    void CloseClipboardForApp() override { clip.End(); }
    Handle GetData(U f) override { return clip.Get(f); }
    bool ClearClipboard() override { return clip.Clear(); }
    bool PublishData(U f,Handle h) override { return clip.Publish(f,U(h)); }
    Handle Allocate(U f,std::size_t bytes) override { return clip.Allocate(f,U(bytes)); }
    wchar_t* Lock(Handle h) override { return clip.Lock(U(h)); }
    void Unlock(Handle h) override { clip.Unlock(U(h)); }
    void Release(Handle h) override { clip.Release(U(h)); }
    int Dialog(Handle,const wchar_t*,const wchar_t*,U) override { Check(false);return 0; }
};
struct Native : maui64::Edit {
    Host host;
    AppWindowServices services{host};
    MauiControlLua owner{vm.Get(),&services};
    void Build() {
        Edit::Build();
        edit->mWindows=owner.WindowServices();
    }
    void Probe() {
        Set("");
        Event({11,28,0});
        Check(edit->mText.empty());
    }
    void Event(Input ev) {
        MauiEvent input;
        input.type=EMauiEventType(ev.type);
        input.x=ev.x;
        input.keyCode=int(ev.key);
        input.rawKeyCode=int(ev.key+7);
        input.modifiers=ev.mods;
        edit->mRootFrame=nullptr;
        Check(!edit->HandleEvent(input));
        edit->mRootFrame=root.get();
        Check(!lua_gettop(vm.Get()));
    }
    void Move(float x,bool up) {
        MauiEvent input;
        input.type=up?MET_ButtonRelease:MET_MouseMotion;
        input.x=x;
        Check(MAUI_GetDragger()==edit.get() && MAUI_DragKey()==301);
        if (up) MAUI_GetDragger()->OnRelease(input);
        else MAUI_GetDragger()->OnMove(input);
    }
    void Drop() {
        MAUI_SetDragger(nullptr,nullptr,nullptr);
        Check(!MAUI_GetDragger() && !MAUI_DragKey());
    }
    void Enabled(bool on) { edit->EnableInput(on); }
};
} // namespace mauitest
int main(int argc,char** argv) { return mauitest::InputCases<mauitest::Native>(argc,argv); }
