#include "GameDisplaySetup.h"
#include "CommandLine.h"
#include "D3DDevice.h"
#include "DisplayOptions.h"
#include "Resolution.h"
#include "UserOptions.h"
#include "UserPrefs.h"
#include <algorithm>
#include <cstdlib>

namespace Moho {
namespace {
using Context=GameDisplayHost::Context;
constexpr unsigned width=1024,height=768;

Context::API RequestedAPI(const CommandLine& command) {
    return command.Find("/D3D10")?Context::D3D10:Context::D3D9;
}

void Dimensions(gpg::gal::Head& head,bool fullscreen,const std::string* pair) {
    head.fullscreen=fullscreen;
    head.mode.width=unsigned(std::max(1024,std::atoi(pair[0].c_str())));
    head.mode.height=unsigned(std::max(fullscreen?768:720,std::atoi(pair[1].c_str())));
}
} // namespace

int GameDisplaySetup::Integer(const char* name) const {
    auto* display=host.primary.display;
    if (display && display->option) return display->option(name);
    return display && display->user?GetUserOptionInteger(display->user,name):0;
}

std::string GameDisplaySetup::Text(const char* name) const {
    if (text) return text(name);
    auto* display=host.primary.display;
    return display && display->user?GetUserOptionString(display->user,name):std::string{};
}

int GameDisplaySetup::Preference(const char* key,int fallback) const {
    return host.primary.prefs?host.primary.prefs->ReadInt(key,fallback):fallback;
}

void GameDisplaySetup::Restore(Context& config) const {
    auto& heads=config.heads;
    if (Text("secondary_adapter")!="disabled" && Text("primary_adapter")!="windowed") {
        heads.emplace_back();
        heads[0].fullscreen=heads[1].fullscreen=true;
        auto main=Resolution(Text("primary_adapter")).mode;
        if (main.width && main.height && main.refresh) heads[0].mode=main;
        heads[1].mode=Resolution(Text("secondary_adapter")).mode;
    } else if (Text("primary_adapter")!="windowed") {
        heads[0].fullscreen=true;
        heads[0].mode=Resolution(Text("primary_adapter")).mode;
    } else {
        heads[0].mode.width=unsigned(Preference("Windows.Main.width",width));
        heads[0].mode.height=unsigned(Preference("Windows.Main.height",height));
    }
}

WindowPoint GameDisplaySetup::Position(const CommandLine& command) const {
    WindowPoint point;
    DisplayOptions::Values values;
    if (command.Find("/position",2,&values)) {
        point.x=std::atoi(values[0].c_str());
        point.y=std::atoi(values[1].c_str());
    } else {
        point.x=Preference("Windows.Main.x",point.x);
        point.y=Preference("Windows.Main.y",point.y);
    }
    if (nearestMonitor) {
        auto bounds=nearestMonitor(point);
        point.x=std::max(bounds.x0,std::min(point.x,bounds.x1));
        point.y=std::max(bounds.y0,std::min(point.y,bounds.y1));
    }
    return point;
}

bool GameDisplaySetup::Initialize(const CommandLine& command) {
    host.primary.configuring=host.secondary.configuring=true;
    CD3DDevice::windowsCursor=command.Find("/D3D10");
    Context config(RequestedAPI(command));
    config.vsync=Integer("vsync")==1;
    auto& heads=config.heads;
    heads.emplace_back();
    heads[0].mode={width,height,60};
    DisplayOptions options(command);
    DisplayOptions::Values args;
    if (options.SafeMode()) {
        heads[0].fullscreen=true;
    } else if (options.DualHead(args)) {
        heads.emplace_back();
        Dimensions(heads[0],true,args.data());
        Dimensions(heads[1],true,args.data()+(args.size()==4?2:0));
        allowAdapterOptions=false;
    } else if (options.Fullscreen(args)) {
        Dimensions(heads[0],true,args.data());
        allowAdapterOptions=false;
    } else if (options.Windowed(args)) {
        Dimensions(heads[0],false,args.data());
        allowAdapterOptions=false;
    } else Restore(config);
    if (heads.size()==1 && options.Adapter(args))
        config.adapter=unsigned(std::atoi(args.front().c_str()));
    if (options.Maximize()) allowAdapterOptions=false;
    bool windowed=!heads[0].fullscreen;
    auto position=windowed?Position(command):WindowPoint{};
    int samples=Integer("antialiasing");
    for (auto& head:heads) {
        head.sampleType=unsigned(samples>>5);
        head.sampleQuality=unsigned(samples&31);
    }

    // The maximize switch suppresses adapter selection. The actual frame
    // creation receives false on both attempts. A retry keeps the original
    // position and requested API, but starts with fresh device defaults.
    const std::string title="Supreme Commander 2";
    auto attempt=[&] {
        if (create) return create(title,false,position,config);
        return windows && windows->Create(command,title,false,position,config);
    };
    if (!attempt()) {
        config=Context(RequestedAPI(command));
        heads.emplace_back();
        heads[0].fullscreen=true;
        heads[0].mode={width,height,0};
        if (!attempt()) return false;
    }
    auto* display=host.primary.display;
    if (!display || !display->context) return false;
    const Context& active=display->context();
    if (int(active.vertexProfile)<4 || int(active.pixelProfile)<8) return false;
    if (registerOptions) registerOptions(windowed);
    else settings.Register(*display,windowed,allowAdapterOptions);
    if (initializeMovies) initializeMovies();
    host.primary.configuring=host.secondary.configuring=false;
    return true;
}
} // namespace Moho
