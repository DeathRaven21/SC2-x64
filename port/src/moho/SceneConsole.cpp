#include "SceneConsole.h"
#include "gpg/Str.h"
#include <cstdlib>

namespace Moho::draw {
namespace {
using Settings=SceneRenderSettings;

void Switch(bool& flag,const std::string& text) {
    auto value=gpg::STR_ToLower(text.c_str());
    if (value=="false") flag=false;
    else if (value=="true") flag=true;
}

// A bare command preserves all fields. With an argument the switch is
// processed first, and a wrong number of values clears just the switch.
bool Override(const ConsoleArgs& args,bool& flag,std::size_t size) {
    if (args.size()<=1) return false;
    Switch(flag,args[1]);
    if (args.size()==size) return true;
    flag=false;
    return false;
}
} // namespace

void SceneConsole::ToggleSkeletons(const ConsoleArgs&) {
    Settings::showSkeletons=!Settings::showSkeletons;
    if (Settings::setSkeletons) Settings::setSkeletons(Settings::showSkeletons);
}

void SceneConsole::Fog(const ConsoleArgs& args) {
    if (Override(args,Settings::fogOverride,3)) Switch(Settings::fogEnabled,args[2]);
}

void SceneConsole::Depth(const ConsoleArgs& args) {
    if (Override(args,Settings::depthOfFieldOverride,9)) {
        for (unsigned i=0;i<7;++i)
            Settings::depthValues[i]=float(std::atof(args[i+2].c_str()));
    }
}

void SceneConsole::Shadow(const ConsoleArgs& args) {
    if (Override(args,Settings::shadowDepthOverride,3))
        Settings::shadowDepth=float(std::atof(args[2].c_str()));
}
} // namespace Moho::draw