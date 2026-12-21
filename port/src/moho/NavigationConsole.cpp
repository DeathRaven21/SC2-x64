#include "NavigationConsole.h"
#include "NavigationManager.h"
#include "SimulationEnums.h"
#include "UnitNavigation.h"
#include "gpg/Str.h"
#include "gpg/Decimal.h"
#include <map>

namespace Moho {
namespace {
const char* OnOff(bool value) { return value ? "on":"off"; }

// 0xb4e8f0 builds a temporary source list. This executable discards the
// text, retaining only the command's one-line confirmation.
std::string Sources(const NavigationRouteState& path) {
    std::string text;
    if (path.mStarts.empty()) return text;
    text="\r\n Sources: ";
    int index=0;
    for (const auto& entry:path.mStarts) {
        const auto& start=entry.second;
        text+=gpg::STR_Printf("%d(pos[%d,%d] dist[%d]) ",index++,
                             start.mCell.x,start.mCell.z,start.mCost);
    }
    return text;
}
} // namespace

NavigationDebugCommands::NavigationDebugCommands(Console& console)
    : mLog(console,"gpnav_LogRequests","Toggle gpnav path request logging on/off.",
        [this](const ConsoleArgs&) {                                          // 0x662760
            logRequests=!logRequests;
            ConsolePrint("AiNav: gpnav path request logging %s ",OnOff(logRequests));
        }),
      mCushion(console,"gpnav_SlotCushion","Sets the cushion space between group slot squares.",
        [this](const ConsoleArgs& args) { Cushion(args); }),
      mGrid(console,"gpnav_SlotGridSize","Sets the group slot grid size.",
        [this](const ConsoleArgs& args) { GridSize(args); }),
      mDynamic(console,"gpnav_Dynamic","Toggle gpnav dynamic paths.",
        [this](const ConsoleArgs&) {                                          // 0x6628b0
            if (!manager) return;
            auto& paths=manager->Paths();
            paths.SetPriorityEnabled(!paths.PriorityEnabled());
            ConsolePrint("AiNav: Dynamic flow fields is now %s ",OnOff(paths.PriorityEnabled()));
        }),
      mMerging(console,"gpnav_PathMerging","Toggle gpnav path merging.",
        [this](const ConsoleArgs&) {                                          // 0x662900
            if (!manager) return;
            auto& paths=manager->Paths();
            paths.SetReuseEnabled(!paths.ReuseEnabled());
            ConsolePrint("AiNav: Allow path merging %s ",OnOff(paths.ReuseEnabled()));
        }),
      mCosts(console,"gpnav_DumpAgentCostField",
        "gpnav DUMP currently selected unit's path request's input/output fields 100x100 unit pos.",
        [this](const ConsoleArgs& args) { DumpCosts(args); }),
      mAgents(console,"gpnav_DumpAgentPathUsage","gpnav DUMP agent PATH USAGE.",
        [this](const ConsoleArgs&) { DumpAgents(); }),
      mMemory(console,"gpnav_DumpPathMemUsage","gpnav DUMP path manager MEMORY usage.",
        [this](const ConsoleArgs&) { DumpMemory(); }) {}

void NavigationDebugCommands::Cushion(const ConsoleArgs& args) {
    if (manager && args.size()>1) {
        double value=gpg::STR_Atof(args[1].c_str());
        if (value>=0) manager->SetSlotCushion(float(value));
    }
    ConsolePrint("AiNav: Group Slot Cushion is now %.2f ",manager ? manager->SlotCushion():1.5f);
}

void NavigationDebugCommands::GridSize(const ConsoleArgs& args) {
    if (manager && args.size()>1) {
        double value=gpg::STR_Atof(args[1].c_str());
        if (value>0) manager->SetSlotGridSize(float(value));
    }
    ConsolePrint("AiNav: Group SlotGridSize is now %.2f ",manager ? manager->SlotGridSize():1.f);
}

void NavigationDebugCommands::DumpCosts(const ConsoleArgs& args) {
    // The extra-argument path in this build does not print or write files.
    if (args.size()>1) return;
    auto* agent=manager ? manager->Agent(debugAgent):nullptr;
    if (!agent) {
        ConsolePrint("CANT DUMP without Debug Agent, Select a unit for Dump to work. Or pass in '1' to dump ALL.");
        return;
    }
    auto* type=PathMoveTypeName(EPathMoveType(agent->mTag));
    int id=int(agent->mAgentId);
    if (auto route=agent->ActiveRoute()) {
        Sources(route->State());
        ConsolePrint("Dumped agent[%d]'s path request. Type %s",id,type);
    } else if (AgentCosts(*agent)) {
        ConsolePrint("Dumped agent[%d]'s pos In it's cost field. Type %s",id,type);
    } else ConsolePrint("Dumping without agent[%d] cost field",id);
}

void NavigationDebugCommands::DumpAgents() {
    if (!manager) return;
    // 0xb42c80 looks up group requests and each agent's source node.
    for (unsigned id:manager->GroupOrder())
        (void)manager->mGroups[id]->mState.mRoute.lock();
    for (unsigned id:manager->AgentOrder()) {
        if (auto route=manager->Agent(id)->FirstRoute())
            (void)route->State().mStarts.lower_bound(id);
    }
    ConsolePrint("Dumped Agent Path Usage");
}

void NavigationDebugCommands::DumpMemory() {
    if (!manager) return;
    // 0xb4def0 groups the live handles by their shared path data and
    // drops the temporary map. The same confirmation is used here.
    std::map<const NavigationRouteState*,unsigned> paths;
    for (unsigned id:manager->Paths().Order())
        paths.emplace(&manager->Paths().Route(id)->State(),id);
    ConsolePrint("Dumped Agent Path Usage");
}
} // namespace Moho