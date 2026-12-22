#include "FrontendMods.h"
#include "LuaPath.h"
#include "LuaTable.h"
#include "LuaUtility.h"
#include "RuleScript.h"
#include "SimLuaArchive.h"
#include "UserPrefs.h"

namespace Moho {
void LoadOfficialSessionMods(lua_State* state) {
    auto query=LuaImportedField(state,"/lua/system/mods.lua","GetOfficialDLCModForSession");
    auto value=CallForResult(query);
    LuaRawAssign(SimGlobals(state),"__active_mods",value);
}

void ClearSessionMods(lua_State* state) {
    LuaRawAssign(SimGlobals(state),"__active_mods",{});
}

void SessionModSettings::SetEnabled(CUserPrefs& prefs,lua_State* state,bool value) {
    if (enabled!=value) MarkChanged();
    if (!value) ClearSessionMods(state);
    auto profile=prefs.Read("profile");
    if (!LuaIsNil(profile)) {
        auto profiles=LuaRawField(profile,"profiles");
        auto current=LuaRawIndex(profiles,prefs.ReadInt("profile.current",0));
        if (!LuaIsNil(current)) {
            auto options=LuaRawField(current,"options");
            if (!LuaIsNil(options)) {
                LuaRawAssignBool(options,"DLCEnabled",value);
                prefs.WriteObject("profile",profile);
                if (prefs.HasFile()) prefs.Save();
            }
        }
    }
    enabled=value;
}
} // namespace Moho
