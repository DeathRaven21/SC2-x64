#include "GameWindow.h"
#include "MainMenu.h"
#include "UserPrefs.h"
#include "gamewindow_fixture.h"

namespace gamewindow {
using namespace Moho;
struct Native {
    CUserPrefs prefs;
    MainMenuHost services;
    MainMenu menu{services};
    GameWindowHost host;

    Native() {
        host.prefs=&prefs;
        host.menu=&menu;
        host.create=[](const wchar_t* caption,WindowPoint p,WindowSize s,int style,const wchar_t* name) {
            Create(caption,p.x,p.y,s.width,s.height,U(style),name);
            return std::uintptr_t(0x100000005ULL);
        };
        host.minimumSize=[](WindowSize s) { Limit(s.width,s.height); };
        host.icon=Icon;
        host.maximize=Maximize;
        host.minimized=Minimized;
        host.destroy=Destroy;
        host.exitLoop=Exit;
        host.position=[] { WindowPoint p;Position(p.x,p.y);return p; };
        host.loading=[] { return current.Loading(); };
        host.blocked=[] { return current.Blocked(); };
        host.moviePlaying=[] { return current.Movie(); };
        services.localize=Lookup;
        services.exit=Exit;
        services.dialog=[](const MainMenuDialog& d) {
            Prompt(d.message.c_str(),d.accept.c_str(),d.cancel.c_str());
            Check(bool(d.confirm));
            if (current.Accept()) d.confirm();
        };
    }

    void Step(Case c) {
        host.configuring=c.Configuring();
        auto panel=std::make_unique<WSupComFrame>(host,c.Title(),WindowPoint{c.X(),c.Y()},
            WindowSize{c.Width(),c.Height()},int(c.seed));
        Check(panel->WindowHandle()==0x100000005ULL && !panel->maximized && !panel->resizing);
        auto& events=WSupComFrame::Events();
        Check(events.size()==2 && events[0].event==WSupComFrame::Event::Close &&
              events[1].event==WSupComFrame::Event::Move);
        panel->Maximize(c.Maximize());
        panel->Dispatch(events[1].event);
        panel->Dispatch(events[0].event);
        Output(prefs.ReadInt("Windows.Main.x",-77),prefs.ReadInt("Windows.Main.y",-88),
               panel->resizing,panel->maximized);
    }
};
} // namespace gamewindow

int main(int argc,char** argv) {
    return gamewindow::Run<gamewindow::Native>(argc,argv);
}
