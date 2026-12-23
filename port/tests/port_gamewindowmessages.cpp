#include "gamewindowmessages_fixture.h"
#include "GameWindow.h"
#include "GameDisplay.h"
#include "UserPrefs.h"
#include <memory>

namespace frameevents {
using namespace Moho;
struct Native {
    CUserPrefs prefs;
    GameWindowHost host;
    GameDisplayHost display;
    GameDisplayHost::Context mode;
    std::unique_ptr<WSupComFrame> frame;

    Native() {
        host.prefs=&prefs;
        host.display=&display;
        host.create=[](const wchar_t*,WindowPoint,WindowSize,int,const wchar_t*) {
            return std::uintptr_t(0x120000034ULL);
        };
        display.process=[](unsigned m,std::uintptr_t w,std::intptr_t l) { return Handler('p',m,U(w),U(l)); };
        display.defaultProcess=[](unsigned m,std::uintptr_t w,std::intptr_t l) { return Handler('d',m,U(w),U(l)); };
        display.execute=Command;
        display.clientSize=[] { WindowSize size;Client(size.width,size.height);return size; };
        display.setClientSize=[](WindowSize s) { Set(s.width,s.height); };
        display.ready=[] { return Status()==0; };
        display.blank=Blank;
        display.blankFrames=BlankFrames;
        display.reset=[this](const auto& next) {
            Check(&mode!=&next && mode.heads.data()!=next.heads.data());
            Reset(next);
        };
        display.option=Option;
        display.bounds=[](std::uintptr_t handle) {
            Check(handle==0x120000034ULL);
            Bounds();
            return gpg::Rect2i{-11,20,width+7,height+16};
        };
        display.clip=[](const gpg::Rect2i* rect) {
            if (rect) Clip(rect->x0,rect->y0,rect->x1,rect->y1);
            else Release();
        };
    }
    void Begin(Case c) {
        mode=c.Display();
        host.configuring=c.Configuring();
        display.context={};
        if (c.Renderer()) display.context=[this]() -> const auto& { Context();return mode; };
        display.resizeClient={};
        if (c.Client()) display.resizeClient=[](WindowRect r,U f) { Size(r.x,r.y,r.width,r.height,f); };
        frame=std::make_unique<WSupComFrame>(host,"Simulation",WindowPoint{},WindowSize{},0);
        display.mainWindow=frame.get();
        frame->maximized=c.Maximized();
    }
    void Send(bool fallback,U m,U w,U l) {
        auto result=fallback?frame->DefaultProcess(m,w,l):frame->Process(m,w,l);
        State(U(result),frame->resizing,frame->maximized,frame->active);
    }
    void Stored() {
        Prefs(prefs.ReadInt("Windows.Main.width",-1),prefs.ReadInt("Windows.Main.height",-2),
              prefs.ReadBool("Windows.Main.maximized",false));
    }
    void End() {
        Check(mode.heads[0].mode.width==1280 && mode.heads[0].mode.height==720);
        display.mainWindow=nullptr;
        frame.reset();
        mode.heads.clear();
        display.UpdateCursor();
    }
};
} // namespace frameevents

int main(int argc,char** argv) {
    return frameevents::Run<frameevents::Native>(argc,argv);
}
