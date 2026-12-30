#pragma once
#include "terrain_frame_native.h"
#include "../src/moho/D3DDevice.h"
#include "../src/moho/D3DResources.h"
#include "gpg/Texture.h"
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
    // Only the standalone test harness displays diagnostics in the title.
#ifdef SC2_BIN_PREVIEW
    static constexpr bool diagnosticTitle=false;
#else
    static constexpr bool diagnosticTitle=true;
#endif
    void SetDiagnosticTitle(const wchar_t* text) const {
        if (diagnosticTitle) SetWindowTextW(window,text);
    }
    struct Input { UINT type; WPARAM key; LPARAM point; bool afterRelease=false; };
    bool releasedCapture=false,captureOnPress=true;
    std::function<bool(int,int)> sceneCapturesLeft;
    bool UseWindowCapture(UINT msg,LPARAM point) const {
        if (!captureOnPress) return false;
        switch (msg) {
        case WM_LBUTTONDOWN: case WM_LBUTTONDBLCLK:
            return !sceneCapturesLeft || !sceneCapturesLeft(short(LOWORD(point)),short(HIWORD(point)));
        case WM_RBUTTONDOWN: case WM_MBUTTONDOWN: case WM_RBUTTONDBLCLK: case WM_MBUTTONDBLCLK:
            return true;
        default:return false;
        }
    }
    std::vector<Input> events;
    bool quit=false,minimized=false,watching=false,overflow=false,nativeCursor=false;
    bool returnToMenu=false,allowAdapterOptions=true;
    const bool interactive;
    HWND window;
    GameWindowHost frameHost;
    GameDisplayHost clientDisplay;
    std::optional<WSupComFrame> frame;
    bool moved=false,clientChanged=false,inSizeMove=false;
    void (*onMinimize)(bool)=nullptr;
    Display display;
    gal::DeviceD3D9& renderer;
    explicit Window(bool visible,lua_State* user=nullptr,CUserPrefs* prefs=nullptr)
        :interactive(visible),window(nullptr),display(nullptr),renderer(Open(visible,user,prefs)) {
        // The PC frame and the render child share one HWND in the player.
        // Bind the frame only after CreateWindow and device startup have
        // finished sending their initial size notifications.
        if (!frame) {
            frameHost.create=[this](const wchar_t*,WindowPoint,WindowSize,std::int32_t,const wchar_t*) {
                return reinterpret_cast<GameWindowHost::Handle>(window);
            };
            frame.emplace(frameHost,"Supreme Commander 2",WindowPoint{},WindowSize{int(width),int(height)},0);
        }
        frameHost.display=&clientDisplay;
        clientDisplay.context=[this]() -> const gal::DeviceContext& { return RequestedDisplay(); };
        clientDisplay.clientSize=[this] {
            RECT rect{};
            Require(GetClientRect(window,&rect)!=0,"Read player client size");
            return WindowSize{int(rect.right),int(rect.bottom)};
        };
        clientDisplay.resizeClient=[this](WindowRect rect,unsigned) {
            auto actual=clientDisplay.clientSize();
            if (!IsZoomed(window) && (actual.width!=rect.width || actual.height!=rect.height))
                FitClient(rect.width,rect.height);
        };
        clientDisplay.ready=[] { return true; };
        clientDisplay.reset=[this](const auto& mode) { RequestDisplay(mode); };
        if (frame && prefs) {
            frameHost.position=[this] {
                RECT bounds{};
                Require(GetWindowRect(window,&bounds)!=0,"Read player position");
                return WindowPoint{int(bounds.left),int(bounds.top)};
            };
            frameHost.minimized=[this] { return minimized || IsIconic(window); };
            frameHost.prefs=prefs;
        }
    }
    // A PC mouse is a textured D3D9 device cursor. Keep a weak sheet so
    // changing a level or resetting the device can release all its surfaces.
    std::weak_ptr<ID3DTextureSheet> cursorSheet;
    int cursorX=0,cursorY=0;
    bool cursorBound=false,cursorShown=false;
    void HidePointer() {
        if (cursorShown) renderer.ShowCursor(false);
        cursorShown=false;
    }
    void ResetPointer() {
        HidePointer();
        cursorBound=false;
        cursorSheet.reset();
    }
    bool DevicePointer(const std::shared_ptr<ID3DTextureSheet>& sheet,int x,int y) {
        POINT screen;
        if (!sheet || !IsWindowVisible(window) || minimized || !GetCursorPos(&screen)) {
            HidePointer();
            return false;
        }
        const auto over=WindowFromPoint(screen);
        RECT client;
        if ((over!=window && !IsChild(window,over)) || !GetClientRect(window,&client) ||
            !ScreenToClient(window,&screen) || !PtInRect(&client,screen)) {
            HidePointer();
            return false;
        }
        if (cursorSheet.lock()!=sheet || x!=cursorX || y!=cursorY) {
            auto texture=sheet->GetTexture();
            auto* access=dynamic_cast<gal::TextureAccess9*>(texture.get());
            auto* source=access?access->SurfaceTexture():nullptr;
            IDirect3DSurface9* image=nullptr;
            auto* device=renderer.Native();
            if (!source || !device || FAILED(source->GetSurfaceLevel(0,&image)) || !image) {
                HidePointer();
                return false;
            }
            // FrameCommands9::SetCursor (0xb9d2d0) discards the result.
            // Keep it here so a driver that rejects this image can use
            // the regular quad cursor in the same frame.
            cursorBound=SUCCEEDED(device->SetCursorProperties(x,y,image));
            image->Release();
            cursorSheet=sheet;
            cursorX=x;
            cursorY=y;
            if (!cursorBound) HidePointer();
        }
        if (cursorBound && !cursorShown) {
            renderer.ShowCursor(true);
            cursorShown=true;
        }
        return cursorBound;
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
                   std::strcmp(argv[3],"--test-resize")==0 ||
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
            // 0xc9d701 clamps even wxDefaultPosition to the nearest monitor.
            // Passing CW_USEDEFAULT here would cascade fresh windows, moving
            // the same desktop pointer onto different buttons on a reset.
            if (!head.fullscreen) {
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
        DWORD style=exclusive?WS_POPUP:WS_OVERLAPPEDWINDOW;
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
        // The PC applies the wx frame minimum to the outer rectangle on
        // creation. WM_GETMINMAXINFO cannot do that here until the HWND is
        // bound. Hidden render checks have no desktop frame to constrain.
        if (visible && !exclusive) {
            const auto minimum=self->frameHost.minimum;
            box.right=std::max(box.right,box.left+minimum.width);
            box.bottom=std::max(box.bottom,box.top+minimum.height);
        }
        auto hwnd=CreateWindowExW(extra,cls.lpszClassName,L"Supreme Commander 2",
                         style,exclusive?0:left,exclusive?0:top,box.right-box.left,box.bottom-box.top,
                         nullptr,nullptr,cls.hInstance,self);
        Require(hwnd!=nullptr,"Create skirmish window");
        if (visible && !exclusive) {
            RECT client{};
            if (!GetClientRect(hwnd,&client) || client.right<=0 || client.bottom<=0) {
                DestroyWindow(hwnd);
                throw std::runtime_error("Read initial player client size");
            }
            // Size the first back buffer, camera and HUD to the same client.
            width=unsigned(client.right);
            height=unsigned(client.bottom);
        }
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
            // Let Windows handle borders and the system menu. Don't
            // overwrite an active device cursor with the class arrow.
            if (LOWORD(l)==HTCLIENT && IsWindowVisible(hwnd)) {
                if (self->cursorShown) return TRUE;
                if (!self->nativeCursor) {
                    SetCursor(nullptr);
                    return TRUE;
                }
            }
            break;
        case WM_CLOSE: self->quit=true; return 0; // release the device before destroying its HWND
        case WM_GETMINMAXINFO:
            if (hwnd==self->window && !self->frameHost.configuring &&
                (GetWindowLongPtrW(hwnd,GWL_STYLE)&WS_THICKFRAME)) {
                // The wx frame constrains the outer tracking rectangle.
                // WSupComFrame::Resize clamps the client on release.
                auto& minimum=reinterpret_cast<MINMAXINFO*>(l)->ptMinTrackSize;
                minimum={self->frameHost.minimum.width,self->frameHost.minimum.height};
                return 0;
            }
            break;
        case WM_ENTERSIZEMOVE: self->inSizeMove=true; break;
        case WM_EXITSIZEMOVE: self->inSizeMove=false; break;
        case WM_SIZE:
            if ((w==SIZE_MAXIMIZED || w==SIZE_RESTORED) && hwnd==self->window &&
                !self->frameHost.configuring && (GetWindowLongPtrW(hwnd,GWL_STYLE)&WS_THICKFRAME))
                self->clientChanged=true;
            break;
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
            if (self->UseWindowCapture(msg,l) && IsWindowVisible(hwnd)) SetCapture(hwnd);
            try {
                // Releasing our Win32 capture may generate one extra move
                // at the release point. Keep real moves at that point distinct.
                const bool firstMove=msg==WM_MOUSEMOVE && self->releasedCapture;
                if (msg>=WM_MOUSEFIRST && msg<=WM_MOUSELAST) self->releasedCapture=false;
                self->events.push_back({msg,w,l,firstMove});
            } catch (...) { self->overflow=true; }
            if ((msg==WM_LBUTTONUP || msg==WM_RBUTTONUP || msg==WM_MBUTTONUP) &&
                !(w&(MK_LBUTTON|MK_RBUTTON|MK_MBUTTON)) && GetCapture()==hwnd)
                self->releasedCapture=ReleaseCapture()!=0;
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
        // CScApp::Frame (0xc9e030) checks IsIconic. A visible window that
        // loses focus keeps its audio. Also handle exclusive device waits,
        // which pump messages without running a normal player frame.
        const bool iconic=IsIconic(window)!=FALSE;
        if (iconic!=minimized) {
            minimized=iconic;
            if (onMinimize) onMinimize(minimized);
            std::printf("Minimized %s\n",minimized?"true":"false");
        }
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
                    ResetPointer();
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
    // Options scripts run inside input dispatch. Wait until the frame ends
    // before changing the HWND or releasing any of the D3D targets.
    std::optional<gal::DeviceContext> nextDisplay;
    std::optional<WindowPoint> windowedPosition;
    const gal::DeviceContext& RequestedDisplay() const {
        return nextDisplay?*nextDisplay:renderer.GetContext();
    }
    void RequestDisplay(const gal::DeviceContext& mode) {
        if (mode.heads.size()!=1 || (!interactive && mode.GetHead(0).fullscreen)) return;
        const auto& current=renderer.GetContext();
        const auto& a=current.GetHead(0);
        const auto& b=mode.GetHead(0);
        if (b.mode.width<1024 || b.mode.height<(b.fullscreen?768u:720u) ||
            b.mode.width>16384 || b.mode.height>16384) return;
        if (a.fullscreen==b.fullscreen && a.mode.width==b.mode.width &&
            a.mode.height==b.mode.height && (!b.fullscreen || a.mode.refresh==b.mode.refresh) &&
            a.sampleType==b.sampleType && a.sampleQuality==b.sampleQuality &&
            current.vsync==mode.vsync) nextDisplay.reset();
        else nextDisplay=mode;
    }
    // Size changes can arrive during input, in the modal border loop, or
    // synchronously inside a mode change. Commit only the final client at a
    // frame boundary, before dispatching any clicks in its new coordinates.
    void CommitClientSize() {
        if (!clientChanged || minimized || inSizeMove) return;
        clientChanged=false;
        const auto& head=RequestedDisplay().GetHead(0);
        if (head.fullscreen || renderer.GetContext().GetHead(0).fullscreen) return;
        const auto size=clientDisplay.clientSize();
        if (size.width<=0 || size.height<=0) return;
        const bool zoomed=IsZoomed(window)!=FALSE;
        if (frame->maximized==zoomed && unsigned(size.width)==head.mode.width &&
            unsigned(size.height)==head.mode.height) return;
        if (zoomed || frame->maximized) {
            frame->Process(WM_SIZE,zoomed?SIZE_MAXIMIZED:SIZE_RESTORED,0);
        } else {
            // Coalesced drag, keyboard size and Snap all finish through
            // the PC end-of-resize path, including Windows.Main.width/height.
            frame->DefaultProcess(WM_SYSCOMMAND,SC_SIZE,0);
            frame->Process(WM_EXITSIZEMOVE,0,0);
        }
        if (frameHost.prefs) frameHost.prefs->RequestSave();
    }
    void FitClient(int w,int h) {
        RECT rect{0,0,w,h};
        Require(AdjustWindowRectEx(&rect,DWORD(GetWindowLongPtrW(window,GWL_STYLE)),FALSE,
                                  DWORD(GetWindowLongPtrW(window,GWL_EXSTYLE)))!=0,"Client dimensions");
        frameHost.configuring=true;
        auto ok=SetWindowPos(window,nullptr,0,0,rect.right-rect.left,rect.bottom-rect.top,
                             SWP_NOACTIVATE|SWP_NOMOVE|SWP_NOZORDER);
        frameHost.configuring=false;
        Require(ok!=0,"Set player client size");
    }
    void FitWindow(const gal::Head& head) {
        const bool full=head.fullscreen;
        frameHost.configuring=true;
        if (IsZoomed(window)) {
            ShowWindow(window,SW_RESTORE);
            frame->Maximize(false);
            // Restore to the normal frame location after fullscreen. A
            // maximized frame can extend beyond the monitor on every side.
            RECT bounds{};
            if (full && GetWindowRect(window,&bounds))
                windowedPosition=WindowPoint{int(bounds.left),int(bounds.top)};
        }
        auto style=DWORD(GetWindowLongPtrW(window,GWL_STYLE));
        style&=~(WS_OVERLAPPEDWINDOW|WS_POPUP);
        style|=full?WS_POPUP:WS_OVERLAPPEDWINDOW;
        SetWindowLongPtrW(window,GWL_STYLE,LONG_PTR(style));
        RECT rect{0,0,LONG(head.mode.width),LONG(head.mode.height)};
        Require(AdjustWindowRectEx(&rect,style,FALSE,DWORD(GetWindowLongPtrW(window,GWL_EXSTYLE)))!=0,
                "Display mode dimensions");
        WindowPoint p{0,0};
        if (!full) {
            if (windowedPosition) p=*windowedPosition;
            else if (auto* prefs=frameHost.prefs)
                p={prefs->ReadInt("Windows.Main.x",0),prefs->ReadInt("Windows.Main.y",0)};
        }
        Require(SetWindowPos(window,full?HWND_TOP:HWND_NOTOPMOST,p.x,p.y,
                             rect.right-rect.left,rect.bottom-rect.top,
                             SWP_NOACTIVATE|SWP_FRAMECHANGED)!=0,"Change display frame");
        frameHost.configuring=false;
    }
    bool WaitForDisplay() {
        MsgWaitForMultipleObjects(0,nullptr,FALSE,50,QS_ALLINPUT);
        PumpMessages();
        return !quit;
    }
    bool ReadPresentation(D3DPRESENT_PARAMETERS& params) {
        IDirect3DSwapChain9* chain=nullptr;
        if (FAILED(renderer.Native()->GetSwapChain(0,&chain)) || !chain) return false;
        auto rc=chain->GetPresentParameters(&params);
        chain->Release();
        return SUCCEEDED(rc);
    }
    void ApplyDisplay() {
        auto next=std::move(*nextDisplay);
        nextDisplay.reset();
        const auto prior=renderer.GetContext();
        const auto& old=prior.GetHead(0);
        if (!old.fullscreen) {
            RECT rect{};
            if (GetWindowRect(window,&rect)) windowedPosition=WindowPoint{int(rect.left),int(rect.top)};
        }
        const auto& requested=next.GetHead(0);
        bool fit=old.fullscreen!=requested.fullscreen ||
                 (requested.fullscreen && (old.mode.width!=requested.mode.width ||
                                            old.mode.height!=requested.mode.height));
        bool fallback=false;
        RecoverDisplay([this] {
            return renderer.Test()==gal::DeviceStatus::Lost?
                   gal::DeviceStatus::Lost:gal::DeviceStatus::NeedsReset;
        },[&]() {
            if (fit) {
                FitWindow(next.GetHead(0));
                fit=false;
            }
            auto rc=renderer.TryReset(next);
            if (FAILED(rc) && rc!=D3DERR_DEVICELOST && rc!=D3DERR_DEVICENOTRESET && !fallback) {
                std::fprintf(stderr,"Display mode rejected (0x%08x), restoring previous mode\n",unsigned(rc));
                fallback=true;
                next=prior;
                FitWindow(old);
                rc=renderer.TryReset(next);
            }
            if (SUCCEEDED(rc)) {
                const auto& head=renderer.GetContext().GetHead(0);
                width=head.mode.width;
                height=head.mode.height;
                moved=false;
                std::printf("PC display applied %s %ux%u refresh %u sync %d\n",
                            head.fullscreen?"fullscreen":"windowed",width,height,
                            head.mode.refresh,int(renderer.GetContext().vsync));
                D3DPRESENT_PARAMETERS params{};
                if (ReadPresentation(params))
                    std::printf("PC display swap interval %u samples %u quality %lu\n",
                                unsigned(params.PresentationInterval),unsigned(params.MultiSampleType),
                                static_cast<unsigned long>(params.MultiSampleQuality));
            }
            return rc;
        },[this] { return WaitForDisplay(); });
    }
    void Poll() {
        PumpMessages();
        // Defer Lua preference writes until outside the window procedure.
        // WM_MOVE can also be sent synchronously during a graphics reset.
        if (moved && frame && frameHost.prefs && !frameHost.minimized() &&
            !renderer.GetContext().GetHead(0).fullscreen) {
            moved=false;
            frame->OnMove();
            frameHost.prefs->RequestSave();
        }
        if (quit || minimized) return;
        CommitClientSize();
        if (nextDisplay) ApplyDisplay();
        else RecoverDisplay([this] { return renderer.Test(); },
                            [this] { return renderer.TryReset(); },
                            [this] { return WaitForDisplay(); });
    }
    void ExerciseReset() {
        // WM_DISPLAYCHANGE can invalidate a hidden swap chain between
        // drawing the preview and starting the simulated loss. Finish
        // any real recovery before observing the two forced attempts.
        Require(!IsWindowVisible(window),"Reset requires a hidden player");
        if (renderer.Test()!=gal::DeviceStatus::Ready) Poll();
        Require(!quit && !IsWindowVisible(window) && renderer.Test()==gal::DeviceStatus::Ready,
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
