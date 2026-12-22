#include "mauiframe_native.h"
#include "../src/moho/UIManager.h"
#include "../src/moho/MauiCursorLua.h"
#include "../src/moho/D3DResources.h"
#include "../src/moho/UIState.h"
#include "../src/moho/UIKeyMap.h"
#include "../src/moho/UIConsole.h"
#include "../src/moho/SimConsoleCommands.h"
#include "../src/moho/MauiInputCapture.h"
#include "../src/moho/MauiDragger.h"
#include "uimanagerframes_fixture.h"

namespace mauitest {
struct Native : FrameRoot {
    struct Dragger final : IMauiDragger {
        void OnCancel() override { std::puts("cancel"); }
    } dragger;
    struct Resources final : ID3DDeviceResources {
        CursorSheet LoadTexture(const char*,ResourceWatcher*,bool) override { std::abort(); }
        CursorSheet LoadCachedTexture(const char*,ResourceWatcher*,bool) override { std::abort(); }
    } resources;
    MauiCursorHost service{resources};
    MauiCursorLua cursors{vm.Get(),service};
    ScopedWeakPtr<CScriptObject> weak;
    Console registry;
    UIKeyMap keys{registry};
    SimConsoleContext view;
    UIConsole console{registry,view};
    UIState state{console,registry,vm.Get()};
    UIWindow windows[4];
    CUIManager& m=CUIManager::Get();
    U sizes[4]{};

    void Begin(U n,U count) {
        Check(Reinitialize());
        Check(m.State()==vm.Get() && keys.Name(254)=="UnknownFE");
        for (U j=0;j<count;++j) {
            windows[j].clientSize=[=] {
                int call=int(++sizes[j]);
                return std::make_pair(int(n*7+j*67)+call,400-int(n+j)-call);
            };
            windows[j].capture=[](bool value) { std::puts(value?"capture":"release"); };
            Check(m.AddWindow(&windows[j],nullptr)==int(j));
        }
    }
    bool Reinitialize() { return m.Initialize(vm.Get(),keys); }
    void TrackCursor() {
        Check(m.Cursor() && cursors.Current()==m.Cursor());
        weak.Set(m.Cursor());
    }
    bool Reset(bool value) {
        auto* L=value?vm.Get():nullptr;
        bool result=m.Reset(L,state);
        Check(!weak.Get() && !cursors.Current());
        Check(m.State()==L && !MAUI_GetDragger() && !MAUI_DragKey());
        Check(!MauiFrameInput::HasCapture() && !MAUI_InputCaptures().Any());
        return result;
    }
    void Verify(U count,bool fail) {
        Check(m.HasFrames()==bool(count) && m.Frames().size()==count);
        for (U i=0;i<count;++i) {
            auto* f=m.Frame(i);
            auto& handlers=windows[i].Handlers();
            if (fail && i+1==count) { Check(!f && handlers.size()==1);continue; }
            Check(f && f->mRenderPass==8 && m.Frames()[i].use_count()==1);
            Check(handlers.size()==2 && handlers.back().input==&f->Input());
        }
    }
    void Resize(U head,int w,int h) { m.Resize(head,w,h,state); }
    void Clear(int head) { m.ClearChildren(head); }
    void Rebuild(U head) {
        m.RebuildDrawOrder(head);
        if (auto* f=m.Frame(head)) Check(f->mDrawOrder.size()==3);
    }
    bool Beat() { return m.OnBeat(state); }
    void Pause(bool value) { m.Pause(value); }
    void Capture(U head) {
        auto* f=m.Frame(head);
        f->CapturePointer(true);
        MAUI_InputCaptures().Add(f);
        auto event=MAUI_MakePointerEvent();
        event.keyCode=34;
        MAUI_SetDragger(nullptr,&dragger,&event);
        Check(MAUI_DragKey()==34 && MAUI_InputCaptures().Any());
    }
    void Finish() {
        CUIManager::Destroy();
        for (auto& w:windows) Check(w.Handlers().empty());
        Check(!Joystick::Get().HandlerOwner() && !Joystick::Get().Mapper());
    }
};
} // namespace mauitest
int main(int argc,char** argv) { return mauitest::ManagerCases<mauitest::Native>(argc,argv); }