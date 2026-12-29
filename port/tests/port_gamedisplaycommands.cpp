#include "GameDisplayCommands.h"
#include "UserPrefs.h"
#include "gamedisplaycommands_fixture.h"

namespace displaycmd {
using namespace Moho;
struct Native {
    Console console;
    GameWindowsHost host;
    GameDisplaySetup setup{host};
    GameDisplayHost display;
    CUserPrefs prefs;
    GameDisplayHost::Context mode;
    WSupComFrame frame;
    struct ReleaseCheck {
        Console& console;
        ~ReleaseCheck() { for (auto c:commands) Check(!console.Find(c.name)); }
    } release{console};
    GameDisplayCommands actions{console,setup};
    Native():frame(Setup(),"Simulation",{},{},0) {
        actions.frame=&frame;
        actions.setStyle=Style;
        actions.removeTopmost=Topmost;
        actions.resizeFrame=[](WindowRect r,U flags) { Resize(r.x,r.y,r.width,r.height,flags); };
        actions.refresh=Refresh;
        display.execute=Command;
        display.mainWindow=&frame;
        display.context=[this]() -> const auto& { Context();return mode; };
        display.setClientSize=[](WindowSize size) { SaveSize(size.width,size.height); };
        display.resizeClient=[](WindowRect r,U flags) { Size(r.x,r.y,r.width,r.height,flags); };
        display.blank=Blank;
        display.reset=[this](const auto& next) {
            Check(host.primary.configuring && host.secondary.configuring);
            Check(&mode!=&next && mode.heads.data()!=next.heads.data());
            NewMode(next);
        };
        display.option=Option;
        display.bounds=[](std::uintptr_t key) {
            Check(key==0x120000034ULL || key==0x77);
            Rect(key==0x77?0x77:0x34);
            return gpg::Rect2i{-5,19,327,592};
        };
        display.clip=[](const gpg::Rect2i* rect) {
            if (rect) Clip(rect->x0,rect->y0,rect->x1,rect->y1);
            else Release();
        };
    }
    GameWindowHost& Setup() {
        host.primary.display=&display;
        host.primary.create=[](const wchar_t*,WindowPoint,WindowSize,int,const wchar_t*) {
            return std::uintptr_t(0x120000034ULL);
        };
        host.primary.maximize=Maximize;
        return host.primary;
    }
    void DescribeCommand(CommandName c) {
        auto* cmd=console.Find(c.name);
        Check(cmd);
        Describe(cmd->Name(),cmd->Help());
    }
    void Begin() {
        host.primary.minimum={MinWidth(),MinHeight()};
        host.primary.prefs=Stored()?&prefs:nullptr;
        prefs.WriteInt("Windows.Main.Previous.width",SavedWidth());
        prefs.WriteInt("Windows.Main.Previous.height",SavedHeight());
        mode=Mode();
    }
    void Execute(const char* name,const char* arg,U n) {
        ConsoleArgs args{name};
        if (n) args.emplace_back(arg);
        if (n==1) args.emplace_back("extra");
        console.Find(name)->Execute(args);
        Check(!host.primary.configuring && !host.secondary.configuring);
    }
    void End() {
        Check(mode.heads.front().mode.width==1280);
        actions.ToggleCursorClip({"SC_ToggleCursorClip"});
        actions.ScaleLOD({"SC_CameraScaleLOD","-1"});
    }
};
void PendingPresentation() {
    Console console;
    GameWindowsHost host;
    GameDisplaySetup setup{host};
    GameDisplayHost display;
    host.primary.display=&display;
    GameDisplayHost::Context pending;
    pending.heads.resize(2);
    pending.heads[0].mode.width=1600;
    pending.heads[1].mode.width=1280;
    pending.vsync=true;
    unsigned resets=0;
    display.context=[&]() -> const auto& { return pending; };
    display.reset=[&](const auto& next) {
        Check(host.primary.configuring && host.secondary.configuring);
        pending=next;
        ++resets;
    };
    GameDisplayCommands actions(console,setup);
    console.Execute("SC_AntiAliasingSamples 131");
    console.Execute("SC_VerticalSync 0");
    Check(resets==2 && !pending.vsync && pending.heads.size()==2);
    Check(pending.heads[0].mode.width==1600 && pending.heads[1].mode.width==1280);
    for (auto& h:pending.heads) Check(h.sampleType==4 && h.sampleQuality==3);
    console.Execute("SC_AntiAliasingSamples 0");
    Check(resets==3 && !pending.vsync);
    for (auto& h:pending.heads) Check(!h.sampleType && !h.sampleQuality);
    Check(!host.primary.configuring && !host.secondary.configuring);
}
} // namespace displaycmd
int main(int argc,char** argv) {
    displaycmd::PendingPresentation();
    return displaycmd::Run<displaycmd::Native>(argc,argv);
}
