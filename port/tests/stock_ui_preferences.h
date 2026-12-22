#pragma once
#include "stock_skirmish_native.h"
#include "../src/moho/UserOptions.h"
#include "../src/moho/UserPrefsLua.h"
#include "../src/moho/UserDumpLua.h"

// Keep previews isolated from installed profiles. These scripts create the
// first profile, supply the shipped defaults, and edit the private data VM.
namespace stockprofile {
struct Profile {
    Moho::CUserPrefs data;
    Moho::UserPrefsLua lua{data};
    Moho::UserPreferenceBindings bindings;
    Moho::UserDumpLua dump{data};
    Moho::UserDumpBindings debug;
    explicit Profile(Moho::LuaInitGroups& groups) : bindings(groups,lua),debug(groups,dump) {}

    void Initialize(lua_State* L) {
        Moho::EnsureUserProfile(L,"Player");
        stockskirmish::Require(Moho::GetUserProfileName(L)=="Player" && data.SavePending(),
                               "Create local player profile");
        stockskirmish::Script(L,R"lua(
local prefs=import('/lua/user/prefs.lua')
assert(prefs.GetProfileCount()==1 and prefs.GetOption('display_eta')==false)
local options=import('/lua/ui/options/optionsLogic.lua').GetCurrent()
assert(GetOptions('display_eta')==false and options.wheel_sensitivity==40)
)lua");
        data.Flush();
    }
};
} // namespace stockprofile
