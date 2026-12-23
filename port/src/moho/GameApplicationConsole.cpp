#include "GameApplicationConsole.h"
#include "GameApplicationTrace.h"
#include "GameRules.h"
#include "UnitBlueprint.h"
#include "UserOrder.h"
#include "UserLuaConsole.h"
#include "gpg/Str.h"
#include <algorithm>
#include <cstring>

namespace Moho {
GameApplicationConsole::GameApplicationConsole(Console& c)
    :userState([] { return UserLuaConsole::Current().Get()!=nullptr; }),
     findUnit(c,"FindUnit","Find a unit by a (case insensitive) string contained in its description.",
              [this](const auto& args) { FindUnit(args); }),
     timestamp(c,"timestamp","Dump out EXE timestamp",[](const auto&) {         // 0xca21a0
         ConsolePrint("Exe timestamp : %s","Mon Sep 13 11:06:16 2010");
     }),
     entityDialog(c,"SC_CreateEntityDialog","Create object editing box for the primary selected unit",
                  [this](const auto&) { CreateEntityDialog(); }),
     luaWindow(c,"SC_LuaDebugger","Open Lua debugger window",[this](const auto&) {
         if (userState && userState() && showLuaWindow) showLuaWindow();        // 0xca22c0
     }),
     startLog(c,"SC_StartMemoryLog","Start up memory logging to filename",[this](const auto& args) {
         if (trace && args.size()==2) trace->Open(args[1].c_str());              // 0xca2380
     }),
     stopLog(c,"SC_StopMemoryLog","Stop memory logging",[this](const auto&) {
         if (trace) trace->Close();                                             // 0xca23c0
     }) {}

void GameApplicationConsole::FindUnit(const ConsoleArgs& args) const {
    if (!view || !rules || args.size()<2) return;
    std::vector<std::string> terms;
    for (std::size_t i=1;i<args.size();++i) terms.push_back(gpg::STR_ToLower(args[i].c_str()));
    auto* units=rules->Units();
    if (!units) return;
    const auto catalog=*units;
    // The PC command starts with the copied catalog size, then adds every displayed match.
    unsigned count=unsigned(catalog.size());
    for (const auto& [id,bp]:catalog) {
        if (!bp) continue;
        const auto& title=bp->mDisplay.mDisplayName;
        auto text=gpg::STR_ToLower(title.c_str());
        if (std::all_of(terms.begin(),terms.end(),[&](const std::string& term) {
                return std::strstr(text.c_str(),term.c_str())!=nullptr;
            })) {
            ConsolePrint("%s - %s",id.c_str(),title.c_str());
            ++count;
        }
    }
    ConsolePrint("%d units matching",int(count));
}

void GameApplicationConsole::CreateEntityDialog() const {
    if (!view) return;
    auto selection=SelectedUserUnits(*view);
    if (selection.empty()) return;
    auto* unit=selection.begin()->second.Get();
    auto* bp=unit?dynamic_cast<RUnitBlueprint*>(unit->mBlueprint):nullptr;
    if (bp && edit) edit(gpg::REF_MakeDynamic(bp),bp->mBlueprintId.c_str());
}
} // namespace Moho
