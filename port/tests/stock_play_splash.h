#pragma once
#include "stock_play_frontend.h"
#include "stock_maui_layers.h"
#include "stock_splash.h"
#include "../src/moho/Joystick.h"

namespace stockplay {
// Reuse the menu's device, preferences and primitive batch. The splash
// controls release their movie worker before the title opens its own.
struct SplashWindow {
    using Clock=std::chrono::steady_clock;
    FrontendWindow& title;
    Window& host;
    WindowMovie video;
    stocksplash::Opening opening;
    std::unique_ptr<gpg::ial::DeviceXI> device;
    std::unique_ptr<Joystick> pad;

    explicit SplashWindow(FrontendWindow& screen)
        :title(screen),host(screen.host),opening(screen.ctx.prefs,screen.session.textures.device) {}
    void Start(bool hidden) {
        if (hidden) Require(!IsWindowVisible(host.window),"Startup test must run in a hidden window");
        video.Start(title.session.textures.device,title.ctx.command,hidden);
        opening.Start(video.player,width,height);
    }
    void Input(Window::Input e) {
        auto& input=opening.Root().Input();
        if (e.type==WM_KEYDOWN || e.type==WM_KEYUP) {
            MauiKeyEvent key{e.type==WM_KEYDOWN?MET_KeyDown:MET_KeyUp,int(e.key),int(e.key)};
            input.HandleKey(key);
            return;
        }
        using Mouse=MauiMouseMessage;
        MauiMouseEvent mouse{Mouse::Motion,short(LOWORD(e.point)),short(HIWORD(e.point)),
                             bool(e.key&MK_LBUTTON),bool(e.key&MK_MBUTTON),bool(e.key&MK_RBUTTON),
                             bool(e.key&MK_CONTROL),bool(e.key&MK_SHIFT)};
        switch (e.type) {
        case WM_LBUTTONDOWN: mouse.message=Mouse::LeftDown;break;
        case WM_RBUTTONDOWN: mouse.message=Mouse::RightDown;break;
        case WM_MBUTTONDOWN: mouse.message=Mouse::MiddleDown;break;
        case WM_LBUTTONUP: mouse.message=Mouse::LeftUp;break;
        case WM_RBUTTONUP: mouse.message=Mouse::RightUp;break;
        case WM_MBUTTONUP: mouse.message=Mouse::MiddleUp;break;
        case WM_LBUTTONDBLCLK: mouse.message=Mouse::LeftDClick;break;
        case WM_RBUTTONDBLCLK: mouse.message=Mouse::RightDClick;break;
        case WM_MBUTTONDBLCLK: mouse.message=Mouse::MiddleDClick;break;
        case WM_MOUSEMOVE: break;
        default: return;
        }
        input.HandleMouse(mouse,{});
    }
    void Poll() {
        const auto oldWidth=width,oldHeight=height;
        host.Poll();
        if (!opening.Done() && (oldWidth!=width || oldHeight!=height))
            opening.Root().SetSize(width,height);
        for (auto e:host.events) {
            if (opening.Done() || host.quit) break;
            Input(e);
        }
        host.events.clear();
    }
    void Controller() {
        if (!IsWindowVisible(host.window) || GetForegroundWindow()!=host.window || host.minimized) {
            pad.reset();
            device.reset();
            return;
        }
        if (!pad) {
            using Context=gpg::ial::DeviceContext;
            device=std::make_unique<gpg::ial::DeviceXI>(Context(Context::XInput));
            pad=std::make_unique<Joystick>(device.get());
            pad->SetHandler([this](JoystickEvent& event) {
                if (!opening.Done()) opening.Root().Input().HandleJoystick(event);
            });
        }
        pad->Poll();
        pad->Dispatch();
    }
    void Draw(const char* file=nullptr) {
        auto& r=host.renderer;
        r.SetViewport({0,0,width,height,0,1});
        r.Clear(true,false,false,0xff000000,1,0);
        r.BeginScene();
        MauiLayers::Draw(opening.Root(),title.overlay.Primitives(),width,height,stocksplash::Opening::pass);
        r.EndScene();
        r.GetPipelineState()->ClearTextures();
        if (file) {
            auto rgb=Readback(r,r.GetHeadOutput(0).colors[0],file);
            if (width==1280 && height==768) {
                auto black=[](std::uint32_t pixel) { return pixel==0; };
                Require(std::all_of(rgb.begin(),rgb.begin()+width*24,black) &&
                        std::all_of(rgb.end()-width*24,rgb.end(),black) &&
                        !std::all_of(rgb.begin()+width*24,rgb.begin()+width*25,black) &&
                        !std::all_of(rgb.end()-width*25,rgb.end()-width*24,black),
                        "Exact opening movie letterbox");
            }
        }
        r.Present(0);
    }
    bool Run() {
        Start(false);
        if (opening.Done()) return true;
        host.nativeCursor=false;
        host.SetDiagnosticTitle(L"Supreme Commander 2  |  x64");
        ShowWindow(host.window,SW_SHOWNORMAL);
        auto last=Clock::now();
        while (!host.quit && !opening.Done()) {
            Poll();
            if (host.quit || opening.Done()) break;
            Controller();
            if (opening.Done()) break;
            auto now=Clock::now();
            float elapsed=std::min(.25f,std::chrono::duration<float>(now-last).count());
            last=now;
            opening.Tick(elapsed);
            PlayerAudio::Pump("startup",elapsed);
            if (!opening.Done() && !host.minimized) Draw();
            if (!opening.Done()) MsgWaitForMultipleObjects(0,nullptr,FALSE,16,QS_ALLINPUT);
        }
        return !host.quit;
    }
};
} // namespace stockplay
