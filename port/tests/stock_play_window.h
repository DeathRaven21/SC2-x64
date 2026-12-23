#pragma once
#include "terrain_frame_native.h"
#include "../src/moho/D3DDevice.h"
#include "../src/moho/UserPrefs.h"
#include "../src/moho/LuaTable.h"
#include "../src/moho/UnitOverlay.h"
#include "../src/moho/CommandLine.h"
#include "../src/moho/DisplayOptions.h"
#include "../src/moho/Resolution.h"
#include "../src/moho/UserOptions.h"
#include "../src/moho/GameDisplaySetup.h"
#include "../src/moho/D3DDeviceConsole.h"
#include <algorithm>
#include <cstdlib>
#include <optional>
#include <array>
#include <vector>

// Native window for the local x64 play test. Only interactive modes show it.
// The automated path posts messages to this HWND alone.
namespace stockplay {
using namespace terrainframe;

// Title, loading and play can overlap during a transition. Each live view
// owns its own sheets and HUD batch. Keep them on the engine's existing
// device listener list alongside the movie players.
struct ViewResources final : D3DDeviceListener {
    draw::UnitOverlay& overlay;
    CD3DDeviceResources& pool;
    std::function<void()> releaseScene,restoreScene;
    ViewResources(draw::UnitOverlay& hud,CD3DDeviceResources& resources)
        :overlay(hud),pool(resources) {
        CD3DDevice::Get().Subscribe(*this);
    }
    void OnDeviceEvent(const SD3DDeviceEvent& event) override {
        if (event.type==SD3DDeviceEvent::Lost) {
            overlay.LoseResources();
            if (releaseScene) releaseScene();
            pool.LoseResources();
        } else {
            pool.RestoreResources(false);
            overlay.RestoreResources();
            if (restoreScene) restoreScene();
        }
    }
};

struct Window {
    struct Input { UINT type; WPARAM key; LPARAM point; };
    std::vector<Input> events;
    bool quit=false,minimized=false,watching=false,overflow=false,nativeCursor=false;
    bool returnToMenu=false,allowAdapterOptions=true;
    HWND window;
    GameWindowHost frameHost;
    std::optional<WSupComFrame> frame;
    bool moved=false;
    Display display;
    gal::DeviceD3D9& renderer;
    explicit Window(bool visible,lua_State* user=nullptr,CUserPrefs* prefs=nullptr)
        :window(nullptr),display(nullptr),renderer(Open(visible,user,prefs)) {
        if (frame && prefs && !renderer.GetContext().GetHead(0).fullscreen) {
            frameHost.position=[this] {
                RECT bounds{};
                Require(GetWindowRect(window,&bounds)!=0,"Read player position");
                return WindowPoint{int(bounds.left),int(bounds.top)};
            };
            frameHost.minimized=[this] { return minimized || IsIconic(window); };
            frameHost.prefs=prefs;
        }
    }
    unsigned MaxAnisotropy() const {
        D3DCAPS9 caps{};
        auto* device=renderer.Native();
        if (!device || FAILED(device->GetDeviceCaps(&caps))) return 1;
        return std::max(1u,unsigned(caps.MaxAnisotropy));
    }
    Window(const Window&)=delete;
    Window& operator=(const Window&)=delete;

    // The original frontend can mix display options with the map,
    // replay and file arguments. Keep them visible to the Lua scripts.
    // Other preview modes still accept a three-argument display suffix.
    inline static bool explicitSize=false;
    inline static int left=CW_USEDEFAULT,top=CW_USEDEFAULT;
    inline static std::optional<CommandLine> displayCommand;
    static void ReadSize(int& argc,char** argv) {
        int first=std::strcmp(argv[3],"--frontend")==0?3:
                  (std::strcmp(argv[3],"--test-startup")==0 ||
                   std::strcmp(argv[3],"--test-display")==0)?4:0;
        if (!first && argc<7) return;
        int start=first?first:argc-4;
        CommandLine command(argc-start,argv+start);
        DisplayOptions options(command);
        DisplayOptions::Values values;
        if (first) {
            // Defer mode selection, clamping, monitor placement and the
            // retry to the same startup routine as the PC application.
            explicitSize=options.SafeMode() || options.Fullscreen(values) || options.Windowed(values);
            displayCommand.emplace(std::move(command));
            return;
        }
        if (!options.Windowed(values)) return;
        width=unsigned(std::max(1024,std::atoi(values[0].c_str())));
        height=unsigned(std::max(720,std::atoi(values[1].c_str())));
        Require(width<=16384 && height<=16384,"Window exceeds renderer limits");
        explicitSize=true;
        argc-=3;
    }

    gal::DeviceD3D9& Open(bool visible,lua_State* user,CUserPrefs* prefs) {
        if (!displayCommand) {
            window=display.window=Create(this,visible,false);
            return display.Open();
        }
        auto& command=*displayCommand;
        GameWindowsHost service;
        GameDisplayHost primary;
        service.primary.display=&primary;
        service.primary.prefs=prefs;
        const bool positioned=command.Find("/position",2) ||
            (prefs && !LuaIsNil(prefs->Read("Windows.Main.x")) && !LuaIsNil(prefs->Read("Windows.Main.y")));
        // Startup options.lua setters leave synchronization and multisampling
        // to GameDisplaySetup. It reads the active profile before device creation.
        primary.user=user;
        GameDisplaySetup setup(service);
        // Only the primary view has an HWND. Let the normal PC switch
        // precedence override a saved resolution, including /windowed.
        setup.text=[user](const char* name) -> std::string {
            if (std::strcmp(name,"primary_adapter")) return "disabled";
            if (!user) return "windowed";
            auto value=GetUserOptionString(user,name);
            if (value.empty() || value=="windowed" || value=="overridden") return "windowed";
            Resolution saved(value);
            const auto& m=saved.mode;
            if (saved.Value()!=value || m.width<1024 || m.height<768 ||
                m.width>16384 || m.height>16384 || !m.refresh) {
                std::puts("Invalid saved resolution, using windowed mode");
                return "windowed";
            }
            return value;
        };
        setup.nearestMonitor=[](WindowPoint p) {
            auto monitor=MonitorFromPoint({p.x,p.y},MONITOR_DEFAULTTONEAREST);
            MONITORINFO info{};
            info.cbSize=sizeof(info);
            if (!GetMonitorInfoW(monitor,&info)) return gpg::Rect2i{p.x,p.y,p.x,p.y};
            const auto& r=info.rcMonitor;
            return gpg::Rect2i{int(r.left),int(r.top),int(r.right),int(r.bottom)};
        };
        gal::DeviceD3D9* device=nullptr;
        primary.context=[&]() -> const GameDisplayHost::Context& { return device->GetContext(); };
        setup.create=[&](const std::string& title,bool,WindowPoint pos,GameDisplayHost::Context& mode) {
            Require(mode.api==gal::DeviceContext::D3D9,"The player requires the Direct3D 9 renderer");
            Require(mode.heads.size()==1,"The player requires one display head");
            auto& head=mode.heads.front();
            if (explicitSize || head.fullscreen || prefs) {
                width=head.mode.width;
                height=head.mode.height;
                // A malformed saved client size must not trigger the
                // fullscreen fallback or an oversized allocation.
                if (!explicitSize && !head.fullscreen &&
                    (width<1024 || height<720 || width>16384 || height>16384)) {
                    std::puts("Invalid saved window size, using 1024x768");
                    width=1024;
                    height=768;
                }
            }
            Require(width<=16384 && height<=16384,"Window exceeds renderer limits");
            if (window) {
                gal::Device::Destroy();
                DestroyWindow(window);
                window=display.window=nullptr;
                events.clear();
                minimized=false;
            }
            left=top=CW_USEDEFAULT;
            if (!head.fullscreen && positioned) {
                left=pos.x;
                top=pos.y;
            }
            // Exercise runs keep the requested geometry but must never
            // switch a live monitor into exclusive display mode.
            bool exclusive=visible && head.fullscreen;
            frameHost.create=[this,visible,exclusive](const wchar_t*,WindowPoint,WindowSize,
                                                     std::int32_t,const wchar_t*) {
                return reinterpret_cast<GameWindowHost::Handle>(Create(this,visible,exclusive));
            };
            frame.emplace(frameHost,title.c_str(),pos,WindowSize{int(width),int(height)},0);
            window=display.window=reinterpret_cast<HWND>(frame->WindowHandle());
            head.mode.width=width;
            head.mode.height=height;
            head.focusWindow=head.deviceWindow=window;
            std::printf("PC display %s %ux%u refresh %u adapter %u exclusive %d\n",
                        head.fullscreen?"fullscreen":"windowed",width,height,head.mode.refresh,
                        mode.adapter,int(exclusive));
            head.fullscreen=exclusive;
            // A saved quality level can disappear after a GPU or driver
            // change. Retry in the same window before GameDisplaySetup's
            // fullscreen fallback. No scene resources exist yet.
            device=head.sampleType<=D3DMULTISAMPLE_16_SAMPLES ? display.TryOpen(mode) : nullptr;
            if (!device && !head.fullscreen && (head.sampleType || head.sampleQuality)) {
                std::printf("Window rejected samples %u quality %u, retrying without AA\n",
                            head.sampleType,head.sampleQuality);
                head.sampleType=head.sampleQuality=0;
                device=display.TryOpen(mode);
            }
            return device!=nullptr;
        };
        // The options owner publishes the UI choices after the device is ready.
        setup.registerOptions=[](bool) {};
        Require(setup.Initialize(command) && device,"Player display startup");
        allowAdapterOptions=setup.allowAdapterOptions && !explicitSize;
        const auto& context=device->GetContext();
        const auto& head=context.GetHead(0);
        std::printf("PC display sync %d samples %u quality %u\n",
                    int(context.vsync),head.sampleType,head.sampleQuality);
        return *device;
    }

    static HWND Create(Window* self,bool visible,bool exclusive) {
        WNDCLASSEXW cls{};
        cls.cbSize=sizeof(cls);
        cls.style=CS_DBLCLKS;
        cls.hInstance=GetModuleHandleW(nullptr);
        cls.lpfnWndProc=Procedure;
        cls.hCursor=LoadCursorW(nullptr,MAKEINTRESOURCEW(32512));
        cls.lpszClassName=L"SC2StockPlay";
        static const ATOM registered=RegisterClassExW(&cls);
        Require(registered!=0,"Window class");
        DWORD style=exclusive?WS_POPUP:(WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX);
        DWORD extra=visible ? 0 : WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE;
        // The PC summary is authored at 1024 by 768. Prefer its full
        // height where the desktop can also fit the border and caption.
        if (visible && !displayCommand && !explicitSize && !exclusive) {
            RECT work{},normal{0,0,LONG(width),768};
            if (SystemParametersInfoW(SPI_GETWORKAREA,0,&work,0) &&
                AdjustWindowRectEx(&normal,style,FALSE,extra) &&
                normal.bottom-normal.top<=work.bottom-work.top) height=768;
        }
        RECT box{0,0,LONG(width),LONG(height)};
        Require(AdjustWindowRectEx(&box,style,FALSE,extra)!=0,"Window dimensions");
        auto hwnd=CreateWindowExW(extra,cls.lpszClassName,L"Supreme Commander 2  |  x64 skirmish test",
                         style,exclusive?0:left,exclusive?0:top,box.right-box.left,box.bottom-box.top,
                         nullptr,nullptr,cls.hInstance,self);
        Require(hwnd!=nullptr,"Create skirmish window");
        std::printf("Player window %ux%u\n",width,height);
        if (left!=CW_USEDEFAULT) std::printf("Player position %d %d\n",left,top);
        return hwnd;
    }
    static LRESULT CALLBACK Procedure(HWND hwnd,UINT msg,WPARAM w,LPARAM l) {
        if (msg==WM_NCCREATE) {
            auto* cs=reinterpret_cast<const CREATESTRUCTW*>(l);
            SetWindowLongPtrW(hwnd,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(cs->lpCreateParams));
        }
        auto* self=reinterpret_cast<Window*>(GetWindowLongPtrW(hwnd,GWLP_USERDATA));
        if (!self) return DefWindowProcW(hwnd,msg,w,l);
        switch (msg) {
        case WM_SETCURSOR:
            // The rendered Maui cursor owns only this window's client area.
            if (!self->nativeCursor && LOWORD(l)==HTCLIENT && IsWindowVisible(hwnd)) {
                SetCursor(nullptr);
                return TRUE;
            }
            break;
        case WM_CLOSE: self->quit=true; return 0; // release the device before destroying its HWND
        case WM_SIZE: self->minimized=w==SIZE_MINIMIZED; break;
        case WM_MOVE:
            if (self->frameHost.prefs && !IsIconic(hwnd)) self->moved=true;
            break;
        case WM_ERASEBKGND: return 1;
        case WM_NCDESTROY: SetWindowLongPtrW(hwnd,GWLP_USERDATA,0); break;
        case WM_SYSKEYDOWN:
        case WM_SYSKEYUP:
            // Preserve Alt+F4 and the window menu for the system.
            if (w==VK_F4 || w==VK_SPACE) return DefWindowProcW(hwnd,msg,w,l);
            msg=msg==WM_SYSKEYDOWN?WM_KEYDOWN:WM_KEYUP;
            [[fallthrough]];
        case WM_CAPTURECHANGED:
        case WM_CANCELMODE:
        case WM_KILLFOCUS:
        case WM_KEYDOWN:
        case WM_KEYUP:
        case WM_CHAR:
        case WM_LBUTTONDOWN: case WM_LBUTTONDBLCLK: case WM_LBUTTONUP:
        case WM_RBUTTONDOWN: case WM_RBUTTONDBLCLK: case WM_RBUTTONUP:
        case WM_MBUTTONDOWN: case WM_MBUTTONDBLCLK: case WM_MBUTTONUP:
        case WM_MOUSEMOVE: case WM_MOUSELEAVE: case WM_MOUSEWHEEL:
            if (msg==WM_MOUSEMOVE && !self->watching && IsWindowVisible(hwnd)) {
                TRACKMOUSEEVENT t{sizeof(t),TME_LEAVE,hwnd,0};
                self->watching=TrackMouseEvent(&t)!=0;
            }
            if (msg==WM_MOUSELEAVE) self->watching=false;
            if (IsWindowVisible(hwnd)) {
                if (msg==WM_LBUTTONDOWN || msg==WM_RBUTTONDOWN || msg==WM_MBUTTONDOWN ||
                    msg==WM_LBUTTONDBLCLK || msg==WM_RBUTTONDBLCLK || msg==WM_MBUTTONDBLCLK)
                    SetCapture(hwnd);
            }
            try {
                self->events.push_back({msg,w,l});
            } catch (...) { self->overflow=true; }
            if ((msg==WM_LBUTTONUP || msg==WM_RBUTTONUP || msg==WM_MBUTTONUP) &&
                !(w&(MK_LBUTTON|MK_RBUTTON|MK_MBUTTON)) && GetCapture()==hwnd)
                ReleaseCapture();
            return 0;
        }
        return DefWindowProcW(hwnd,msg,w,l);
    }
    void PumpMessages() {
        MSG message{};
        while (PeekMessageW(&message,nullptr,0,0,PM_REMOVE)) {
            if (message.message==WM_QUIT) { quit=true; break; }
            TranslateMessage(&message);
            DispatchMessageW(&message);
        }
        Require(!overflow,"Input queue allocation");
    }
    // As in CD3DDevice::RenderFrame, don't draw while the device is lost.
    // Reset may dispatch messages or lose focus again. Keep the suspended
    // scene alive until the driver accepts the reset or the window closes.
    template<class Probe,class Reset,class Wait>
    void RecoverDisplay(Probe probe,Reset reset,Wait wait) {
        bool released=false;
        for (;;) {
            auto state=probe();
            if (state==gal::DeviceStatus::Ready && !released) return;
            if (state!=gal::DeviceStatus::Lost) {
                if (!released) {
                    CD3DDevice::Get().Broadcast({SD3DDeviceEvent::Lost,false});
                    released=true;
                }
                auto rc=reset();
                if (SUCCEEDED(rc)) {
                    CD3DDevice::Get().Broadcast({SD3DDeviceEvent::Created,false});
                    break;
                }
                if (rc!=D3DERR_DEVICELOST && rc!=D3DERR_DEVICENOTRESET) {
                    char message[80];
                    std::snprintf(message,sizeof(message),"Direct3D reset failed (0x%08x)",unsigned(rc));
                    throw std::runtime_error(message);
                }
            }
            if (!wait()) return;
        }
    }
    void Poll() {
        PumpMessages();
        // Defer Lua preference writes until outside the window procedure.
        // WM_MOVE can also be sent synchronously during a graphics reset.
        if (moved && frame && frameHost.prefs && !frameHost.minimized()) {
            moved=false;
            frame->OnMove();
            frameHost.prefs->RequestSave();
        }
        if (quit || minimized) return;
        RecoverDisplay([this] { return renderer.Test(); },
                       [this] { return renderer.TryReset(); },
                       [this] {
                           MsgWaitForMultipleObjects(0,nullptr,FALSE,50,QS_ALLINPUT);
                           PumpMessages();
                           return !quit;
                       });
    }
    void ExerciseReset() {
        Require(!IsWindowVisible(window) && renderer.Test()==gal::DeviceStatus::Ready,
                "Reset requires a hidden, ready player");
        struct Observer final : D3DDeviceListener {
            std::string order;
            void OnDeviceEvent(const SD3DDeviceEvent& e) override {
                Require(!e.initialOrFinal,"Nonterminal reset");
                order+=e.type==SD3DDeviceEvent::Lost?'L':'C';
            }
        } observer;
        CD3DDevice::Get().Subscribe(observer);
        // An initial loss and a second focus change before reset succeeds.
        // The last attempt resets the actual hidden D3D9 swap chain.
        unsigned probes=0,attempts=0,waits=0;
        RecoverDisplay([&] {
            Require(probes<4,"Extra recovery poll");
            return (++probes&1)?gal::DeviceStatus::Lost:gal::DeviceStatus::NeedsReset;
        },[&]() -> HRESULT {
            Require(observer.order=="L","Release once before reset");
            return ++attempts==1?D3DERR_DEVICELOST:renderer.TryReset();
        },[&] { ++waits;return true; });
        Require(probes==4 && attempts==2 && waits==3 && observer.order=="LC" &&
                renderer.Test()==gal::DeviceStatus::Ready,"Reset retry and restore");
        std::puts("Display loss, retry, native reset and restore passed");
    }
    void Post(UINT type,WPARAM key=0,LPARAM point=0) {
        Require(!IsWindowVisible(window),"Exercise window must remain hidden");
        Require(PostMessageW(window,type,key,point)!=0,"Test event delivery");
    }
};
} // namespace stockplay
