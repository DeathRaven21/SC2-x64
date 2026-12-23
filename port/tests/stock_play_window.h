#pragma once
#include "terrain_frame_native.h"
#include "../src/moho/CommandLine.h"
#include "../src/moho/DisplayOptions.h"
#include <algorithm>
#include <cstdlib>
#include <array>
#include <vector>

// Native window for the local x64 play test. Only interactive modes show it.
// The automated path posts messages to this HWND alone.
namespace stockplay {
using namespace terrainframe;

struct Window {
    struct Input { UINT type; WPARAM key; LPARAM point; };
    std::vector<Input> events;
    bool quit=false,minimized=false,watching=false,overflow=false,nativeCursor=false;
    bool returnToMenu=false;
    HWND window;
    Display display;
    gal::DeviceD3D9& renderer;
    explicit Window(bool visible):window(Create(this,visible)),display(window),renderer(display.Open()) {}
    Window(const Window&)=delete;
    Window& operator=(const Window&)=delete;

    // The application accepts the PC windowed aliases and clamps a
    // requested window to 1024 by 720 in GameDisplaySetup. Keep this
    // optional suffix separate from the match-specific command line.
    inline static bool explicitSize=false;
    static void ReadSize(int& argc,char** argv) {
        if (argc<7) return;
        CommandLine command(4,argv+argc-4);
        DisplayOptions::Values values;
        if (!DisplayOptions(command).Windowed(values)) return;
        width=unsigned(std::max(1024,std::atoi(values[0].c_str())));
        height=unsigned(std::max(720,std::atoi(values[1].c_str())));
        Require(width<=16384 && height<=16384,"Window exceeds renderer limits");
        explicitSize=true;
        argc-=3;
    }

    static HWND Create(Window* self,bool visible) {
        WNDCLASSEXW cls{};
        cls.cbSize=sizeof(cls);
        cls.style=CS_DBLCLKS;
        cls.hInstance=GetModuleHandleW(nullptr);
        cls.lpfnWndProc=Procedure;
        cls.hCursor=LoadCursorW(nullptr,MAKEINTRESOURCEW(32512));
        cls.lpszClassName=L"SC2StockPlay";
        Require(RegisterClassExW(&cls)!=0,"Window class");
        DWORD style=WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX;
        DWORD extra=visible ? 0 : WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE;
        // The PC summary is authored at 1024 by 768. Prefer its full
        // height where the desktop can also fit the border and caption.
        if (visible && !explicitSize) {
            RECT work{},normal{0,0,LONG(width),768};
            if (SystemParametersInfoW(SPI_GETWORKAREA,0,&work,0) &&
                AdjustWindowRectEx(&normal,style,FALSE,extra) &&
                normal.bottom-normal.top<=work.bottom-work.top) height=768;
        }
        RECT box{0,0,LONG(width),LONG(height)};
        Require(AdjustWindowRectEx(&box,style,FALSE,extra)!=0,"Window dimensions");
        auto hwnd=CreateWindowExW(extra,cls.lpszClassName,L"Supreme Commander 2  |  x64 skirmish test",
                         style,CW_USEDEFAULT,CW_USEDEFAULT,box.right-box.left,box.bottom-box.top,
                         nullptr,nullptr,cls.hInstance,self);
        Require(hwnd!=nullptr,"Create skirmish window");
        std::printf("Player window %ux%u\n",width,height);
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
    void Poll() {
        MSG message{};
        while (PeekMessageW(&message,nullptr,0,0,PM_REMOVE)) {
            if (message.message==WM_QUIT) { quit=true; break; }
            TranslateMessage(&message);
            DispatchMessageW(&message);
        }
        Require(!overflow,"Input queue allocation");
    }
    void Post(UINT type,WPARAM key=0,LPARAM point=0) {
        Require(!IsWindowVisible(window),"Exercise window must remain hidden");
        Require(PostMessageW(window,type,key,point)!=0,"Test event delivery");
    }
};
} // namespace stockplay
