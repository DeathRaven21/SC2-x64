#include "FrameDumpConsole.h"
#include "SimConsoleCommands.h"
#include "UserDirectories.h"
#include "gpg/Str.h"
#include <cstdlib>
#include <utility>

std::string PLAT_PickFrameDirectory(const std::wstring& start);

namespace Moho::draw {
FrameDumpConsole::FrameDumpConsole(Console& registry,SimConsoleContext& ui,FrameDumpServices services)
    : ui(ui),services(std::move(services)),
      outputFrameNumber(registry,"dump_outputFrameNumber","Starting frame to dump on",state.outputFrameNumber),
      rate(registry,"dump_Rate","Frame rate to use for movie dumps",state.rate),
      frames(registry,"dump_Frames","Toggle dumping of video frames.",[this](const ConsoleArgs&){ Toggle(); }),
      frame(registry,"dump_Frame","Dump a single video frame. A directory can be specified, otherwise it will prompt for one.",
            [this](const ConsoleArgs& args){ Single(args); }) {}

void FrameDumpConsole::Timestamp() {
    state.stamp=LogTimestamp(GameDateTime::Capture(services.clock).timestamp);
    gpg::STR_Replace(&state.stamp," ","_");
    gpg::STR_Replace(&state.stamp,":","");
}

bool FrameDumpConsole::ChooseDirectory() {
    auto start=state.directory;
    if (start.empty()) {
        if (services.profile) start=services.profile();
        else if (const char* profile=std::getenv("USERPROFILE")) start=profile;
        start+="/Desktop/SC_CAPTURE";
    }
    auto wide=gpg::STR_Utf8ToWide(start.c_str());
    if (services.picker) {
        auto result=services.picker(wide);
        if (!result) return false;
        state.directory=std::move(*result);
    } else {
        auto result=PLAT_PickFrameDirectory(wide);
        if (result.empty()) return false;
        state.directory=std::move(result);
    }
    return true;
}

void FrameDumpConsole::Toggle() {
    if (state.Active()) {
        state.remaining=0;
        ConsolePrint("Frame dumping to '%s' stopped at frame %d",state.directory.c_str(),state.outputFrameNumber);
        return;
    }
    state.remaining=ChooseDirectory()?-1:0;
    Timestamp();
}

void FrameDumpConsole::Single(const ConsoleArgs& args) {
    if (args.size()!=2) {
        state.directory=services.screenshots?services.screenshots(ui.lua):
                        UserDirectories::Get().Screenshots(ui.lua);
    } else if (args[1]!=".") state.directory=args[1];
    else if (state.directory.empty() && !ChooseDirectory()) {
        state.remaining=0;
        return;
    }
    state.remaining=1;
    Timestamp();
}
} // namespace Moho::draw
