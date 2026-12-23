#include "GameWindows.h"
#include "GameApplication.h"
#include "RenderViewport.h"
#include "CommandLine.h"
#include "ResourceManager.h"
#include "gamewindows_fixture.h"

namespace gamewindows {
using namespace Moho;
struct PaintContext final : D3DPaintContext {
    void SetBrush(Brush value) override { gamewindows::Brush(value==Black); }
    WindowSize GetSize() const override { return {width,height}; }
    void DrawRectangle(int x,int y,int w,int h) override { Rectangle(x,y,w,h); }
};
struct Window final : D3DWindowHost {
    bool Create(WindowHost* parent,int id,WindowPoint p,WindowSize size,int style,const wchar_t* name) override {
        Check(parent && id==-1 && p.x==-1 && p.y==-1 && !style);
        Check(std::wstring(Title(),Title()+std::strlen(Title()))==name);
        View(size.width,size.height);
        return true;
    }
    HWND GetHandle() const override { return reinterpret_cast<HWND>(0x100000123ULL); }
    std::unique_ptr<D3DPaintContext> BeginPaint() override {
        gamewindows::BeginPaint();
        return std::make_unique<PaintContext>();
    }
    std::intptr_t WindowProc(unsigned,std::uintptr_t,std::intptr_t) override { std::abort(); }
};
struct Renderer final : RenderViewportHost {
    void DrawMiniMap(WRenViewport&) override { std::abort(); }
    void DrawHead(unsigned,const draw::ViewportList::List&,int,int) override { std::abort(); }
    void Capture(int,int,bool,std::shared_ptr<ID3DRenderTarget>) override { std::abort(); }
};
struct Native {
    static ResourceHooks Manual() { ResourceHooks h;h.manual=true;return h; }
    ResourceManager resources{nullptr,Manual()};
    Window parent;
    Renderer renderer;
    GameDisplayHost display;
    GameApplicationHost application;
    GameWindowsHost host;
    Native() {
        application.display=&display;
        application.ticks=[] { return 0; };
        display.blankFrames=Blank;
        display.clientSize=[] { int w,h;Size(w,h);return WindowSize{w,h}; };
        display.setClientSize=[](WindowSize s) { SetSize(s.width,s.height); };
        host.primary.display=&display;
        host.primary.maximize=Maximize;
        host.renderer=&renderer;
        host.parent=&parent;
        host.child=[] { return std::make_unique<Window>(); };
        host.processIdle=Idle;
        for (U index=0;index<2;++index) {
            auto& frame=index?host.secondary:host.primary;
            frame.create=[index](const wchar_t* title,WindowPoint p,WindowSize s,int style,const wchar_t*) {
                std::string name(title,title+std::wcslen(title));
                Created(index,name.c_str(),p.x,p.y,s.width,s.height,style);
                return std::uintptr_t(0x100000010ULL+index);
            };
            frame.destroy=[index] { if (Fail()) Destroy(index); };
        }
        host.show=[](WSupComFrame& frame,bool visible) { Show(U(frame.WindowHandle())-16,visible); };
        host.createDevice=[](auto& context) {
            Device(context.option08,context.HeadCount());
            for (auto& h:context.heads) {
                Check(std::uintptr_t(h.focusWindow)==0x100000010ULL && std::uintptr_t(h.deviceWindow)>~0u);
                Head(h.mode.width,h.mode.height,h.mode.refresh,std::uintptr_t(h.focusWindow),
                     std::uintptr_t(h.deviceWindow));
            }
            return !Fail();
        };
        host.initialize=[](WRenViewport& view) { Check(view.dual==Dual());Initialize(); };
        host.focus=[](WRenViewport& view) { Check(&view==WRenViewport::Get());Focus(); };
        host.ensureLog=Log;
    }
    void Create(int argc,const char* const* argv) {
        CommandLine command(argc,argv);
        CScApp owner(command,resources,{},nullptr,application);
        GameWindows windows(owner,host);
        host.dismissSplash={};
        if (Splash()) host.dismissSplash=Dismiss;
        host.input={};
        if (Input()) host.input=[](WSupComFrame& frame,WRenViewport* view) {
            U id=U(frame.WindowHandle())-16;
            Check(id?!view:view==WRenViewport::Get());
            Attach(id);
        };
        GameDisplayHost::Context config;
        config.heads.resize(Dual()?2:1);
        config.heads[0].fullscreen=Full();
        config.heads[0].mode={U(W()),U(H()),75};
        if (Dual()) { config.heads[1].fullscreen=SecondFull();config.heads[1].mode={1200,730,60}; }
        bool ok=windows.Create(command,Title(),Max(),{X(),Y()},config);
        Check(display.mainWindow==owner.mainWindow && windows.View()==WRenViewport::Get());
        State(ok,owner.mainWindow,owner.secondaryWindow,windows.View());
        windows.Destroy();
        Check(!display.mainWindow && !WRenViewport::Get() && !owner.mainWindow && !owner.secondaryWindow);
    }
};
} // namespace gamewindows

int main(int argc,char** argv) { return gamewindows::Run<gamewindows::Native>(argc,argv); }
