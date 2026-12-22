#include "UserOrderConsole.h"
#include "BuildTemplate.h"
#include "Localization.h"
#include "LuaTable.h"
#include "STIMap.h"
#include "UserCommandMode.h"
#include "UserFrame.h"
#include "UserWorldInput.h"
#include <cstring>
extern "C" {
#include <lua.h>
}

namespace Moho {
UserOrderConsole::UserOrderConsole(Console& console,SimConsoleContext& view)
    : mView(view),
      mIssue(console,"IssueCommand","Issue the buildSilo/dive/stop command to the selected units.",
             [this](const ConsoleArgs& args) { IssueCommand(args); }),
      mMode(console,"StartCommandMode","Set the UI context for some commands.",
            [this](const ConsoleArgs& args) { StartMode(args); }),
      mKill(console,"KillSelectedUnits","kill selected units.",
            [this](const ConsoleArgs&) { if (Active()) Issue(UNITCOMMAND_KillSelf,true); }),
      mDestroy(console,"DestroySelectedUnits","destroy selected units.",
               [this](const ConsoleArgs&) { if (Active()) Issue(UNITCOMMAND_DestroySelf,true); }),
      mGenerate(console,"DebugGenerateBuildTemplateFromSelection",
                "debug generate and enable build templates from the current selection.",
                [this](const ConsoleArgs&) { Template(true); }),
      mClear(console,"DebugClearBuildTemplates","debug clear and disable the build templates.",
             [this](const ConsoleArgs&) { Template(false); }),
      mTeleport(console,"TeleportSelectedUnits","teleport selected units.",
                [this](const ConsoleArgs&) { Teleport(); }),
      mInfo(console,"ProcessInfoPair","set the assist mode flag for the selected units.",
            [this](const ConsoleArgs& args) { ProcessInfoPair(args); }) {}

bool UserOrderConsole::Active() const {
    if (mView.session) return mView.world!=nullptr;
    ConsolePrint("%s",LOC(mView.lua,"<LOC _No_session>").c_str());
    return false;
}

void UserOrderConsole::Issue(EUnitCommandType type,bool clear,bool reselect) {
    auto& orders=mView.world->Orders();
    auto selection=mView.world->CurrentSelection();
    orders.Issue(selection,SUnitCommand(type),clear,false);
    if (reselect) orders.Select(selection);
}

void UserOrderConsole::IssueCommand(const ConsoleArgs& args) {                 // 0xa31e40
    if (!Active() || args.size()<2) return;
    auto name=args[1].c_str();
    if (!_stricmp(name,"Stop")) Issue(UNITCOMMAND_Stop,true,true);
    else if (!_stricmp(name,"Pause")) Issue(UNITCOMMAND_Pause,true,true);
    else if (!_stricmp(name,"Dive")) Issue(UNITCOMMAND_Dive,true);
    else if (!_stricmp(name,"SiloBuildNuke")) Issue(UNITCOMMAND_BuildSiloNuke,false);
    else if (!_stricmp(name,"SiloBuildEMP")) Issue(UNITCOMMAND_BuildSiloEMP,false);
    else if (!_stricmp(name,"SiloBuildAntiNuke")) Issue(UNITCOMMAND_BuildSiloAntiNuke,false);
    else if (!_stricmp(name,"SiloBuildRedirectNuke")) Issue(UNITCOMMAND_BuildSiloRedirectNuke,false);
}

void UserOrderConsole::StartMode(const ConsoleArgs& args) {                    // 0xa32130
    if (!Active() || args.size()<3 || !mView.lua) return;
    auto* L=mView.lua;
    auto current=GetUserCommandMode(L);
    if (!_stricmp(current.name.c_str(),args[1].c_str())) {
        auto field=LuaRawField(current.data,"name");
        if (field.Push()) {
            auto* name=lua_tostring(L,-1);
            bool same=name && !_stricmp(name,args[2].c_str());
            lua_pop(L,1);
            if (same) {
                EndUserCommandMode(L);
                return;
            }
        }
    }
    ERuleBPUnitCommandCaps mask{};
    auto ref=gpg::REF_Make(&mask);
    ref.mType->SetLexical(ref,args[2].c_str());
    for (const auto& entry:mView.selected) {
        auto* unit=dynamic_cast<UserUnit*>(entry.second.Get());
        if (!unit || !(unit->mUnitVariable.mAttributes.mCommandCaps&mask)) continue;
        lua_createtable(L,0,1);
        lua_pushstring(L,args[2].c_str());
        lua_setfield(L,-2,"name");
        UserCommandMode mode{args[1],LuaObject(L,-1)};
        lua_pop(L,1);
        StartUserCommandMode(L,mode);
        return;
    }
}

void UserOrderConsole::Template(bool generate) {                              // 0xa32c20, 0xa32cc0
    if (!Active()) return;
    auto* placement=mView.world->Services().buildTemplate;
    if (!placement) return;
    if (generate) placement->GenerateFromSelection(mView.world->Orders());
    else placement->ClearTemplate();
}

void UserOrderConsole::Teleport() {                                            // 0xa32d60
    if (!Active()) return;
    auto& input=*mView.world;
    auto* map=input.Services().map;
    if (!map) return;
    const auto position=mView.cursor;
    auto selected=input.Orders().Selected();
    for (auto& entry:selected) {
        auto* unit=dynamic_cast<UserUnit*>(entry.second.Get());
        if (!unit || !input.View().MatchesArmy(*unit)) continue;
        VTransform pose{{1,0,0,0},position};
        if (mView.frames) {
            const auto& records=mView.frames->Entries();
            auto it=records.find(unit->mId.value);
            if (it!=records.end() && it->second.object.get()==unit)
                pose.rotation=it->second.data.mTransform28.rotation;
        }
        pose.position.y=float(map->UnitHeight(unit->mLayer,position,
                                               unit->mUnitVariable.mAttributes.mValues[1]));
        input.Orders().driver.WarpEntity(unit->mId,pose);
    }
}

void UserOrderConsole::ProcessInfoPair(const ConsoleArgs& args) {              // 0xa33010
    if (!Active() || args.size()<3) return;
    auto& input=*mView.world;
    auto selected=input.Orders().Selected();
    for (auto& entry:selected) {
        auto* unit=entry.second.Get();
        if (unit && input.View().MatchesArmy(*unit))
            input.Orders().driver.UnitCommand(unit->mId,args[1].c_str(),args[2].c_str());
    }
}
} // namespace Moho
